#!/usr/bin/env python3
"""The Italian Wars — IW Mod Studio (auto-build/CLI companion GUI).

Tkinter is part of the Python standard library; no third-party packages.
The GUI calls tools/iwmod.py for every action, so the CLI remains the single
implementation. Run: python3 tools/iwmod_gui.py [--self-test]
"""
from __future__ import annotations

import argparse
import os
import platform
import queue
import re
import subprocess
import sys
import threading
import time
import webbrowser
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = Path(__file__).resolve().parent
CLI = TOOLS / "iwmod.py"


def project_version() -> str:
    try:
        text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        match = re.search(r"project\(\s*italian-wars\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)", text)
        return match.group(1) if match else "?"
    except OSError:
        return "?"


class ModStudio:
    def __init__(self, root):
        import tkinter as tk
        from tkinter import ttk

        self.tk = tk
        self.ttk = ttk
        self.root = root
        root.title("The Italian Wars — IW Mod Studio / Auto-Build")
        root.geometry("1060x760")
        root.minsize(820, 560)
        self.busy = False
        self.buttons = []
        self.queue: queue.Queue = queue.Queue()
        self.last_code = 0

        style = ttk.Style()
        try:
            style.theme_use("clam")
        except Exception:
            pass

        header = ttk.Frame(root, padding=(14, 10, 14, 4))
        header.pack(fill="x")
        ttk.Label(header, text="THE ITALIAN WARS — MOD STUDIO", font=("TkDefaultFont", 16, "bold")).pack(side="left")
        ttk.Label(header, text=f"v{project_version()}  ·  auto-build / modding companion",
                  font=("TkDefaultFont", 10)).pack(side="right")
        ttk.Label(root, text=str(ROOT), foreground="#555").pack(anchor="w", padx=16)

        bar = ttk.Frame(root, padding=(10, 6))
        bar.pack(fill="both", expand=False)

        def group(title):
            frame = ttk.LabelFrame(bar, text=title, padding=8)
            frame.pack(side="left", fill="y", padx=4, pady=2)
            return frame

        def button(parent, text, args, width=18):
            b = ttk.Button(parent, text=text, width=width, command=lambda a=args, t=text: self.run_action(t, a))
            b.pack(fill="x", pady=2)
            self.buttons.append(b)
            return b

        check = group("Check")
        button(check, "Doctor", ["doctor"])
        button(check, "Status", ["status"])
        button(check, "Storage", ["storage"])
        button(check, "Clean owned temp", ["storage", "--clean-safe"])

        build = group("Build / auto-build")
        button(build, "Build Linux", ["build", "--target", "linux"])
        button(build, "Build Windows", ["build", "--target", "windows"])
        button(build, "Build both", ["build", "--target", "both"])
        button(build, "Run tests", ["test"])
        button(build, "Package release", ["package"])
        button(build, "Run game", ["run", "--faction", "0"])

        data = group("Mods / saves")
        button(data, "Inspect save…", ["__inspect_save__"])
        button(data, "New mod…", ["__new_mod__"])
        button(data, "Validate example", ["validate-mod", "tools/iw_examples/sample-mod"])
        button(data, "Validate scenario…", ["__validate_scenario__"])
        button(data, "Save folder", ["__open_save__"])
        button(data, "Plans / docs", ["__open_plans__"])
        button(data, "Open repo folder", ["__open_repo__"])

        info = ttk.Frame(root, padding=(14, 2, 14, 2))
        info.pack(fill="x")
        self.status_var = self.tk.StringVar(value="Ready")
        ttk.Label(info, textvariable=self.status_var).pack(side="left")
        self.spinner = ttk.Progressbar(info, mode="indeterminate", length=160)
        self.spinner.pack(side="right")

        logframe = ttk.LabelFrame(root, text="Log", padding=6)
        logframe.pack(fill="both", expand=True, padx=12, pady=(4, 12))
        self.log = self.tk.Text(logframe, wrap="word", font=("TkFixedFont", 10), state="disabled")
        scroll = ttk.Scrollbar(logframe, orient="vertical", command=self.log.yview)
        self.log.configure(yscrollcommand=scroll.set)
        scroll.pack(side="right", fill="y")
        self.log.pack(side="left", fill="both", expand=True)

        self.append(f"IW Mod Studio — engine {project_version()}\nRepository: {ROOT}\n")
        self.append("This tool wraps tools/iwmod.py. It builds/tests/packages and inspects saves; "
                    "engine content loading and in-GUI content editing are planned "
                    "(see docs/plans/TOOLS_PLAN.md).\n")
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(120, self.poll)

    def append(self, text: str):
        self.log.configure(state="normal")
        self.log.insert("end", text)
        self.log.see("end")
        self.log.configure(state="disabled")

    def set_busy(self, busy: bool, label: str = ""):
        self.busy = busy
        for button in self.buttons:
            button.configure(state="disabled" if busy else "normal")
        if busy:
            self.spinner.start(12)
            self.status_var.set(f"Running: {label} …")
        else:
            self.spinner.stop()
            self.status_var.set(label or "Ready")

    def run_action(self, label: str, args: list[str]):
        if self.busy:
            return
        if args == ["__inspect_save__"]:
            from tkinter import filedialog
            default = Path.home() / ".local/share/italian-wars/campaign.save"
            chosen = filedialog.askopenfilename(title="Inspect campaign save", initialdir=str(default.parent),
                                               filetypes=[("Campaign saves", "*.save"), ("All files", "*.*")])
            if not chosen:
                return
            args = ["inspect-save", chosen]
        elif args == ["__new_mod__"]:
            from tkinter import simpledialog
            title = simpledialog.askstring("New mod", "Mod title:", parent=self.root)
            if not title:
                return
            args = ["new-mod", title]
        elif args == ["__open_plans__"]:
            self.open_path(ROOT / "docs" / "plans" / "README.md")
            return
        elif args == ["__open_repo__"]:
            self.open_path(ROOT)
            return
        elif args == ["__validate_scenario__"]:
            from tkinter import filedialog
            chosen = filedialog.askopenfilename(title="Validate scenario",
                                               initialdir=str(ROOT / "assets" / "data"),
                                               filetypes=[("Scenario JSON", "*.json"), ("All files", "*.*")])
            if not chosen:
                return
            args = ["validate-scenario", chosen]
        elif args == ["__open_save__"]:
            save_dir = Path.home() / ".local/share/italian-wars"
            save_dir.mkdir(parents=True, exist_ok=True)
            self.open_path(save_dir)
            return
        self.set_busy(True, label)
        self.append(f"\n$ iwmod.py {' '.join(args)}\n")
        thread = threading.Thread(target=self.worker, args=(args,), daemon=True)
        thread.start()

    def worker(self, args: list[str]):
        cmd = [sys.executable, str(CLI), *args]
        started = time.time()
        try:
            process = subprocess.Popen(cmd, cwd=str(ROOT), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
            assert process.stdout is not None
            for line in process.stdout:
                self.queue.put(("line", line))
            code = process.wait()
            self.queue.put(("done", (code, time.time() - started)))
        except Exception as exc:
            self.queue.put(("line", f"failed to run: {exc}\n"))
            self.queue.put(("done", (1, time.time() - started)))

    def poll(self):
        try:
            while True:
                kind, payload = self.queue.get_nowait()
                if kind == "line":
                    self.append(payload)
                elif kind == "done":
                    code, elapsed = payload
                    self.last_code = code
                    self.set_busy(False, f"Done — exit code {code}  ({elapsed:.1f}s)")
                    self.append(f"[exit {code}, {elapsed:.1f}s]\n")
                elif kind == "self-test":
                    print("IW Mod Studio self-test:", payload)
                    self.root.after(50, self.root.destroy)
        except queue.Empty:
            pass
        try:
            self.root.after(120, self.poll)
        except Exception:
            pass

    def open_path(self, path: Path):
        path = Path(path)
        if not path.exists():
            self.append(f"Path not found: {path}\n")
            return
        try:
            if os.name == "nt":
                os.startfile(str(path))  # type: ignore[attr-defined]
            elif platform.system() == "Darwin":
                subprocess.Popen(["open", str(path)])
            elif path.is_dir():
                subprocess.Popen(["xdg-open", str(path)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            else:
                webbrowser.open(path.as_uri())
        except Exception as exc:
            self.append(f"Could not open {path}: {exc}\n")

    def close(self):
        if self.busy:
            # Do not kill a running build silently; ask.
            from tkinter import messagebox
            if not messagebox.askyesno("Quit", "A command is still running. Quit anyway?"):
                return
        self.root.destroy()


def self_test() -> int:
    import tkinter as tk
    root = tk.Tk()
    app = ModStudio(root)
    app.run_action("Status (self-test)", ["status", "--json"])
    started = time.time()
    result = {"code": None}

    def poll():
        if not app.busy and app.last_code is not None and time.time() - started > 0.2:
            result["code"] = app.last_code
            print(f"IW Mod Studio self-test OK (exit {app.last_code})")
            root.destroy()
            return
        if time.time() - started > 40:
            print("IW Mod Studio self-test TIMED OUT")
            root.destroy()
            return
        root.after(150, poll)

    root.after(200, poll)
    root.mainloop()
    return 0 if result["code"] == 0 else 1


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="IW Mod Studio — auto-build/modding GUI companion for The Italian Wars")
    parser.add_argument("--self-test", action="store_true", help="create the window, run status, then exit")
    parser.add_argument("--version", action="version", version=f"IW Mod Studio {project_version()}")
    args = parser.parse_args(argv)
    if args.self_test:
        import tkinter  # noqa: F401
        return self_test()
    import tkinter as tk
    root = tk.Tk()
    ModStudio(root)
    root.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
