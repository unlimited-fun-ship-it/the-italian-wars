#!/usr/bin/env python3
"""The Italian Wars — modder / builder CLI (IW Mod Studio companion).

Standard-library only. Wraps CMake, ctest, git, the save text format and the
plans under docs/plans. See docs/plans/TOOLS_PLAN.md for the command map.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "tools"
PLANS = ROOT / "docs" / "plans"
SAVE_VERSIONS = tuple(range(1, 9))
DTOOLS = ["CMake", "c++", "git", "python3"]
SEASONS = ["Spring", "Summer", "Autumn", "Winter"]
RESULTS = ["Ongoing", "Victory", "Defeat"]


# --------------------------------------------------------------------------
# Basic helpers
# --------------------------------------------------------------------------

class ToolError(RuntimeError):
    pass


def run(cmd, cwd=ROOT, check=False, capture=False, dry_run=False):
    if dry_run:
        print("+ " + " ".join(str(c) for c in cmd))
        return subprocess.CompletedProcess(cmd, 0, "", "")
    try:
        return subprocess.run(
            [str(c) for c in cmd], cwd=str(cwd), check=check,
            text=True, capture_output=capture, stdout=None if capture else None,
        )
    except FileNotFoundError as exc:
        raise ToolError(f"required program not found: {cmd[0]}") from exc


def git(args, capture=True):
    return run(["git", *args], capture=capture, check=False)


def version_from_cmake() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\(\s*italian-wars\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)", text)
    return match.group(1) if match else "0.0.0"


def human_bytes(value: float) -> str:
    for unit in ["B", "KB", "MB", "GB", "TB"]:
        if abs(value) < 1024.0 or unit == "TB":
            return f"{value:.1f}{unit}" if unit != "B" else f"{int(value)}B"
        value /= 1024.0
    return f"{value:.1f}TB"


def default_save_path() -> Path:
    if os.environ.get("IW_SAVE"):
        return Path(os.environ["IW_SAVE"])
    if os.name == "nt":
        base = os.environ.get("APPDATA") or str(Path.home() / "AppData" / "Roaming")
        return Path(base) / "italian-wars" / "campaign.save"
    return Path.home() / ".local" / "share" / "italian-wars" / "campaign.save"


def pct(a: int, b: int) -> float:
    return (100.0 * a / b) if b else 0.0


def emit_json(data) -> None:
    print(json.dumps(data, indent=2, sort_keys=False))


def jobs_default() -> int:
    return max(1, os.cpu_count() or 1)


def build_dir_for(target: str) -> Path:
    return ROOT / ("build-release" if target == "linux" else "build-windows")


# --------------------------------------------------------------------------
# Save parsing (v1-v8)
# --------------------------------------------------------------------------

def _split_pipes(rest: str) -> list[str]:
    return rest.split("|")


def parse_save_text(text: str) -> dict:
    """Parse the versioned text save. Returns a JSON-friendly dict."""
    lines = text.splitlines()
    if not lines or not lines[0].startswith("ITALIAN_WARS_SAVE "):
        raise ValueError("not an Italian Wars save (missing ITALIAN_WARS_SAVE header)")
    try:
        version = int(lines[0].split(" ", 1)[1])
    except (ValueError, IndexError) as exc:
        raise ValueError("malformed save version header") from exc
    if version not in SAVE_VERSIONS:
        raise ValueError(f"unsupported save version {version} (expected 1-{SAVE_VERSIONS[-1]})")
    out = {
        "format_version": version, "player": None, "turn": None, "season": None,
        "year": None, "result": None, "reason": "", "treasuries": [],
        "provinces": [], "armies": [], "characters": [], "campaign": "",
    }
    for lineno, line in enumerate(lines[1:], start=2):
        if not line.strip():
            continue
        parts = line.split(" ", 1)
        key = parts[0]
        rest = parts[1] if len(parts) > 1 else ""
        try:
            if key == "campaign":
                out["campaign"] = rest
            elif key == "player":
                out["player"] = int(rest)
            elif key == "turn":
                out["turn"] = int(rest)
            elif key == "season":
                out["season"] = int(rest)
            elif key == "year":
                out["year"] = int(rest)
            elif key == "result":
                out["result"] = int(rest)
            elif key == "reason":
                out["reason"] = rest
            elif key == "treasury":
                out["treasuries"] = [int(tok) for tok in rest.split()]
            elif key == "province":
                toks = rest.split()
                if len(toks) < 3:
                    raise ValueError("province needs id owner garrison")
                province = {
                    "id": int(toks[0]), "owner": int(toks[1]), "garrison": int(toks[2]),
                }
                if version >= 7:
                    if len(toks) < 9:
                        raise ValueError("v7+ province needs buildings/project fields")
                    province.update({
                        "market": int(toks[3]), "walls": int(toks[4]), "barracks": int(toks[5]),
                        "build_type": int(toks[6]), "build_target": int(toks[7]),
                        "build_turns": int(toks[8]),
                    })
                out["provinces"].append(province)
            elif key == "character":
                if version < 6:
                    raise ValueError("character line in a pre-v6 save")
                toks = rest.split(" ", 11)
                if len(toks) < 12:
                    raise ValueError("character needs 11 numeric fields plus name/traits/ancillaries/children")
                name_fields = toks[11].split("|")
                children = [int(x) for x in name_fields[3].split(",") if x] if len(name_fields) >= 4 else []
                out["characters"].append({
                    "id": int(toks[0]), "faction": int(toks[1]), "birth_year": int(toks[2]),
                    "command": int(toks[3]), "can_command": int(toks[4]) != 0,
                    "female": int(toks[5]) != 0, "alive": int(toks[6]) != 0,
                    "death_year": int(toks[7]), "father_id": int(toks[8]), "mother_id": int(toks[9]),
                    "spouse_id": int(toks[10]),
                    "name": name_fields[0] if name_fields else "",
                    "traits": name_fields[1].split(",") if len(name_fields) > 1 and name_fields[1] else [],
                    "ancillaries": name_fields[2].split(",") if len(name_fields) > 2 and name_fields[2] else [],
                    "children": children,
                })
            elif key == "army":
                toks = rest.split(" ", 4)
                if len(toks) < 4:
                    raise ValueError("army needs faction strength province and moves")
                faction, strength, province, moves = (int(x) for x in toks[:4])
                remainder = toks[4] if len(toks) > 4 else ""
                command = 1
                if version >= 3:
                    head = remainder.split(" ", 1)
                    if len(head) < 2:
                        raise ValueError("army needs command and name/general after moves")
                    command = int(head[0])
                    remainder = head[1]
                fields = _split_pipes(remainder) if version >= 3 else [remainder]
                army = {
                    "faction": faction, "strength": strength, "province": province, "moves": moves,
                    "command": command, "name": fields[0] if fields else "",
                    "general": fields[1] if len(fields) > 1 else "",
                    "traits": fields[2].split(",") if len(fields) > 2 and fields[2] else [],
                    "ancillaries": fields[3].split(",") if len(fields) > 3 and fields[3] else [],
                }
                if version >= 5 and len(fields) > 4 and fields[4]:
                    army["companies"] = [int(x) for x in fields[4].split(",") if x]
                if version >= 6 and len(fields) > 5 and fields[5]:
                    army["general_id"] = int(fields[5])
                if version >= 8 and len(fields) > 6 and fields[6]:
                    army["siege_target"] = int(fields[6])
                if version >= 8 and len(fields) > 10 and fields[10]:
                    roster = {}
                    for pair in fields[10].split(","):
                        if "=" in pair:
                            key, value = pair.split("=", 1)
                            roster[key] = int(value)
                    army["roster"] = roster
                out["armies"].append(army)
            else:
                # Unknown future keys are tolerated here; engine validation is stricter.
                out.setdefault("unknown_keys", []).append(key)
        except (ValueError, IndexError) as exc:
            raise ValueError(f"{key} line {lineno}: {exc}") from exc
    if out["player"] is None or out["turn"] is None:
        raise ValueError("save is missing player/turn")
    return out


def summarize_save(parsed: dict) -> dict:
    season = parsed.get("season")
    return {
        "format_version": parsed.get("format_version"),
        "campaign": parsed.get("campaign", ""),
        "player": parsed.get("player"),
        "year": parsed.get("year"),
        "season": SEASONS[season] if isinstance(season, int) and 0 <= season < 4 else season,
        "result": RESULTS[parsed["result"]] if isinstance(parsed.get("result"), int)
                   and 0 <= parsed["result"] < len(RESULTS) else parsed.get("result"),
        "treasuries": parsed.get("treasuries", []),
        "provinces": len(parsed.get("provinces", [])),
        "armies": len(parsed.get("armies", [])),
        "characters": len(parsed.get("characters", [])),
    }


# --------------------------------------------------------------------------
# Commands: status, doctor, storage
# --------------------------------------------------------------------------

def cmd_status(args) -> int:
    version = version_from_cmake()
    branch = git(["rev-parse", "--abbrev-ref", "HEAD"]).stdout.strip() or "unknown"
    head = git(["rev-parse", "--short", "HEAD"]).stdout.strip() or "unknown"
    dirty = bool(git(["status", "--porcelain"]).stdout.strip())
    latest_tag = git(["describe", "--tags", "--abbrev=0"]).stdout.strip()
    build = {name: {"exists": (ROOT / name).is_dir(),
                    "exe": (ROOT / name / ("italian-wars" if name == "build-release" else "italian-wars.exe")).exists()}
             for name in ("build-release", "build-windows")}
    dist_files = sorted(p.name for p in (ROOT / "dist").glob("*")) if (ROOT / "dist").is_dir() else []
    save = default_save_path()
    info = {
        "version": version, "repo": str(ROOT), "branch": branch, "head": head, "dirty": dirty,
        "latest_tag": latest_tag, "builds": build, "dist": dist_files,
        "save_path": str(save), "save_exists": save.exists(),
        "plans": str(PLANS),
    }
    if args.json:
        emit_json(info)
    else:
        print(f"The Italian Wars {version} — {info['repo']}")
        print(f"  branch: {branch}  head: {head}  dirty: {'yes' if dirty else 'no'}  latest tag: {latest_tag or 'none'}")
        for name, data in build.items():
            print(f"  {name}: {'present' if data['exists'] else 'absent'}"
                  f"{' / exe present' if data['exe'] else ''}")
        print(f"  dist: {', '.join(dist_files) or 'empty'}")
        print(f"  save: {save} ({'exists' if save.exists() else 'missing'})")
        print(f"  plans: {PLANS / 'README.md'}")
    return 0


def _tool_version(cmd: list[str]) -> str:
    try:
        result = run(cmd, capture=True)
        text = (result.stdout or result.stderr or "").strip().splitlines()
        return text[0] if text else "present"
    except Exception:
        return ""


def collect_doctor() -> list[dict]:
    checks = []

    def add(name, ok, detail, required=False):
        checks.append({"name": name, "ok": bool(ok), "required": bool(required), "detail": detail})

    add("Python", sys.version_info >= (3, 10), f"{sys.version.split()[0]} (need >=3.10)", True)
    cmake = shutil.which("cmake")
    add("CMake", bool(cmake), _tool_version(["cmake", "--version"]) or "not found", True)
    cxx = shutil.which("c++") or shutil.which("g++") or shutil.which("clang++")
    add("C++ compiler", bool(cxx), _tool_version([cxx or "c++", "--version"]) or "not found", True)
    git_bin = shutil.which("git")
    add("Git", bool(git_bin), _tool_version(["git", "--version"]) or "not found", True)
    for name, exe, required, hint in [
        ("MinGW cross compiler", "x86_64-w64-mingw32-g++", False, "needed for the Windows cross-build"),
        ("Tkinter", None, False, "needed for IW Mod Studio; install python3-tk"),
        ("Wine", "wine", False, "optional Windows smoke testing"),
        ("Xvfb", "xvfb-run", False, "optional headless screenshots/GUI tests"),
        ("xdotool", "xdotool", False, "optional UI automation"),
        ("ImageMagick import", "import", False, "optional screenshots"),
        ("GitHub CLI", "gh", False, "optional online releases/discussions"),
    ]:
        if exe is None:
            try:
                import tkinter  # noqa: F401
                add(name, True, f"Tk {tkinter.TkVersion}", required)
            except Exception:
                add(name, False, hint, required)
        else:
            add(name, bool(shutil.which(exe)), (shutil.which(exe) or "not found") + (" — " + hint if not shutil.which(exe) else ""), required)
    # Disk / tmp
    try:
        usage = shutil.disk_usage("/")
        add("Root disk", usage.free > 5 * 1024 ** 3,
            f"{human_bytes(usage.free)} free of {human_bytes(usage.total)} ({pct(usage.used, usage.total):.1f}% used)", True)
    except Exception as exc:
        add("Root disk", False, str(exc), True)
    tmp = Path("/tmp")
    try:
        usage = shutil.disk_usage(tmp)
        add("/tmp", usage.free > 1 * 1024 ** 3,
            f"{human_bytes(usage.free)} free of {human_bytes(usage.total)} ({pct(usage.used, usage.total):.1f}% used)")
    except Exception as exc:
        add("/tmp", False, str(exc))
    for name in ("build-release", "build-windows"):
        add(name, (ROOT / name).is_dir(), "present" if (ROOT / name).is_dir() else "absent (run configure/build)")
    add("Save file", default_save_path().exists(), str(default_save_path()) + (" exists" if default_save_path().exists() else " (none yet)"))
    return checks


def cmd_doctor(args) -> int:
    checks = collect_doctor()
    missing_required = [c for c in checks if c["required"] and not c["ok"]]
    if args.json:
        emit_json({"ok": not missing_required, "checks": checks})
    else:
        print("iwmod doctor")
        for c in checks:
            mark = "PASS" if c["ok"] else ("FAIL" if c["required"] else "WARN")
            tag = "required" if c["required"] else "optional"
            print(f"  [{mark}] {c['name']} ({tag}): {c['detail']}")
        print("Result: " + ("ready" if not missing_required else "missing required prerequisites"))
    return 0 if not missing_required else 1


def _tmp_report(limit: int = 12) -> dict:
    tmp = Path("/tmp")
    items = []
    if tmp.is_dir():
        for child in tmp.iterdir():
            try:
                if child.is_dir():
                    size = sum(f.stat().st_size for f in child.rglob("*") if f.is_file())
                else:
                    size = child.stat().st_size
                items.append({"name": child.name, "size": size})
            except (OSError, PermissionError):
                continue
    items.sort(key=lambda x: x["size"], reverse=True)
    usage = shutil.disk_usage(tmp)
    return {"path": str(tmp), "total": usage.total, "used": usage.used, "free": usage.free,
            "top": items[:limit]}


def cmd_storage(args) -> int:
    if args.clean_safe:
        removed = []
        for pattern in ("italian-audit*", "italian-wars-night-*"):
            for path in Path("/tmp").glob(pattern):
                if path.is_dir():
                    shutil.rmtree(path, ignore_errors=True)
                    removed.append(str(path))
                elif path.is_file():
                    path.unlink(missing_ok=True)
                    removed.append(str(path))
        print("Removed owned temp paths: " + (", ".join(removed) if removed else "none"))
    root_usage = shutil.disk_usage("/")
    tmp = _tmp_report()
    build = {}
    for name in ("build-release", "build-windows", "dist", "docs", "assets"):
        p = ROOT / name
        if p.exists():
            if p.is_dir():
                build[name] = sum(f.stat().st_size for f in p.rglob("*") if f.is_file())
            else:
                build[name] = p.stat().st_size
    report = {
        "disk": {"total": root_usage.total, "used": root_usage.used, "free": root_usage.free,
                 "percent_used": round(pct(root_usage.used, root_usage.total), 1)},
        "tmp": {"total": tmp["total"], "used": tmp["used"], "free": tmp["free"],
                "percent_used": round(pct(tmp["used"], tmp["total"]), 1),
                "top": [{"name": i["name"], "size": i["size"], "human": human_bytes(i["size"])} for i in tmp["top"]]},
        "repo": {k: {"bytes": v, "human": human_bytes(v)} for k, v in build.items()},
    }
    if args.json:
        emit_json(report)
    else:
        print(f"Root disk: {human_bytes(report['disk']['free'])} free / {human_bytes(report['disk']['total'])} "
              f"({report['disk']['percent_used']}% used)")
        print(f"/tmp: {human_bytes(report['tmp']['free'])} free / {human_bytes(report['tmp']['total'])} "
              f"({report['tmp']['percent_used']}% used)")
        print("Largest /tmp entries:")
        for item in report["tmp"]["top"]:
            print(f"  {item['human']:>9}  /tmp/{item['name']}")
        print("Repo sizes:")
        for name, item in report["repo"].items():
            print(f"  {item['human']:>9}  {name}")
        print("Owned temp cleanup patterns: /tmp/italian-audit*, /tmp/italian-wars-night-* (use --clean-safe).")
    return 0


# --------------------------------------------------------------------------
# Commands: configure, build, test, package, run
# --------------------------------------------------------------------------

def configure_linux(dry_run=False):
    return run(["cmake", "-S", str(ROOT), "-B", str(ROOT / "build-release"), "-DCMAKE_BUILD_TYPE=Release"], dry_run=dry_run)


def configure_windows(dry_run=False):
    if not (shutil.which("x86_64-w64-mingw32-g++") and shutil.which("x86_64-w64-mingw32-gcc")):
        raise ToolError("MinGW-w64 cross compiler not found (x86_64-w64-mingw32-g++/gcc).")
    return run([
        "cmake", "-S", str(ROOT), "-B", str(ROOT / "build-windows"),
        "-DCMAKE_SYSTEM_NAME=Windows",
        "-DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc",
        "-DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++",
        "-DCMAKE_BUILD_TYPE=Release",
    ], dry_run=dry_run)


def cmd_configure(args) -> int:
    if args.dry_run:
        if args.target in ("linux", "both"):
            configure_linux(True)
        if args.target in ("windows", "both"):
            configure_windows(True)
        return 0
    if args.target in ("linux", "both"):
        print("== configure Linux ==")
        result = configure_linux()
        if result.returncode != 0:
            return result.returncode
    if args.target in ("windows", "both"):
        print("== configure Windows cross ==")
        result = configure_windows()
        if result.returncode != 0:
            return result.returncode
    return 0


def build_linux(jobs, dry_run=False):
    if not (ROOT / "build-release" / "CMakeCache.txt").exists():
        print("== configure Linux (build dir absent) ==")
        res = configure_linux(dry_run)
        if dry_run or res.returncode != 0:
            return res
    return run(["cmake", "--build", str(ROOT / "build-release"), "-j", str(jobs)], dry_run=dry_run)


def build_windows(jobs, dry_run=False):
    if not (ROOT / "build-windows" / "CMakeCache.txt").exists():
        print("== configure Windows cross (build dir absent) ==")
        res = configure_windows(dry_run)
        if dry_run or res.returncode != 0:
            return res
    return run(["cmake", "--build", str(ROOT / "build-windows"), "-j", str(jobs)], dry_run=dry_run)


def cmd_build(args) -> int:
    jobs = args.jobs or jobs_default()
    if args.target in ("linux", "both"):
        print("== build Linux ==")
        res = build_linux(jobs, args.dry_run)
        if res.returncode != 0:
            return res.returncode
    if args.target in ("windows", "both"):
        print("== build Windows ==")
        res = build_windows(jobs, args.dry_run)
        if res.returncode != 0:
            return res.returncode
    if not args.dry_run:
        print("Build complete.")
    return 0


def cmd_test(args) -> int:
    ctest_file = ROOT / "build-release" / "CTestTestfile.cmake"
    if not ctest_file.exists():
        print("build-release test directory missing; run: iwmod.py build --target linux")
        return 1
    result = run(["ctest", "--test-dir", str(ROOT / "build-release"), "--output-on-failure"])
    return result.returncode


def _git_head_archive(dest: Path, version: str) -> bool:
    dirty = bool(git(["status", "--porcelain"]).stdout.strip())
    if dirty:
        print("WARNING: working tree is dirty; source archive is from git HEAD, not uncommitted changes.")
    result = subprocess.run(
        ["git", "archive", "--format=tar.gz", f"--prefix=italian-wars-{version}/", "HEAD"],
        cwd=str(ROOT), stdout=open(dest, "wb"), stderr=subprocess.PIPE, text=True,
    )
    return result.returncode == 0


def _sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def _copy_tools(dest: Path):
    ignore = shutil.ignore_patterns("__pycache__", ".cache", "*.pyc")
    shutil.copytree(TOOLS, dest / "tools", ignore=ignore)


def cmd_package(args) -> int:
    version = version_from_cmake()
    if not args.skip_build:
        if cmd_build(argparse.Namespace(target="both", jobs=args.jobs, dry_run=False)) != 0:
            return 1
    if not args.skip_tests:
        if cmd_test(argparse.Namespace()) != 0:
            return 1
    exe_linux = ROOT / "build-release" / "italian-wars"
    exe_win = ROOT / "build-windows" / "italian-wars.exe"
    if not exe_linux.exists() or not exe_win.exists():
        print("Missing built executables; run build before packaging.")
        return 1
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    tmp = ROOT / ".package-tmp"
    if tmp.exists():
        shutil.rmtree(tmp)
    tmp.mkdir()
    try:
        # source
        source = dist / f"italian-wars-{version}-source.tar.gz"
        if not _git_head_archive(source, version):
            print("git archive failed")
            return 1
        docs = ["README.md", "LICENSE", "THIRD_PARTY_NOTICES.md", "RELEASE_NOTES.md"]
        # linux
        linux_root = tmp / f"italian-wars-{version}-linux-x86_64"
        linux_root.mkdir()
        shutil.copy2(exe_linux, linux_root / "italian-wars")
        shutil.copytree(ROOT / "build-release" / "assets", linux_root / "assets")
        for name in docs:
            shutil.copy2(ROOT / name, linux_root / name)
        shutil.copytree(ROOT / "docs", linux_root / "docs")
        _copy_tools(linux_root)
        linux_archive = dist / f"italian-wars-{version}-linux-x86_64.tar.gz"
        with tarfile.open(linux_archive, "w:gz") as tar:
            tar.add(linux_root, arcname=linux_root.name)
        # windows
        win_root = tmp / f"italian-wars-{version}-windows-x86_64"
        win_root.mkdir()
        shutil.copy2(exe_win, win_root / "italian-wars.exe")
        shutil.copytree(ROOT / "build-windows" / "assets", win_root / "assets")
        for name in docs:
            shutil.copy2(ROOT / name, win_root / name)
        shutil.copytree(ROOT / "docs", win_root / "docs")
        _copy_tools(win_root)
        win_archive = dist / f"italian-wars-{version}-windows-x86_64.zip"
        with zipfile.ZipFile(win_archive, "w", zipfile.ZIP_DEFLATED) as zf:
            for path in sorted(win_root.rglob("*")):
                if path.is_file():
                    zf.write(path, path.relative_to(tmp))
        archives = [source, linux_archive, win_archive]
        sums = "\n".join(f"{_sha256(p)}  {p.name}" for p in archives) + "\n"
        (dist / "SHA256SUMS").write_text(sums, encoding="utf-8")
        print("Packaged:")
        for p in [*archives, dist / "SHA256SUMS"]:
            print(f"  {p.relative_to(ROOT)}  ({human_bytes(p.stat().st_size)})")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return 0


def cmd_script_check(args) -> int:
    exe = ROOT / "build-release" / "italian-wars"
    if not exe.exists():
        print("Linux game not built; run: iwmod.py build --target linux")
        return 1
    cmd = [str(exe), "--check-scripts"]
    for mod in args.mods:
        cmd += ["--mod", mod]
    return subprocess.call(cmd, cwd=str(ROOT))


def cmd_run(args) -> int:
    exe = ROOT / "build-release" / "italian-wars"
    if not exe.exists():
        print("Linux game not built; run: iwmod.py build --target linux")
        return 1
    cmd = [str(exe)]
    extra = list(args.extra or [])
    if extra and extra[0] == "--":
        extra = extra[1:]
    if extra:
        cmd += extra
    return subprocess.call(cmd, cwd=str(ROOT))


# --------------------------------------------------------------------------
# Commands: inspect-save, new-mod, validate-mod
# --------------------------------------------------------------------------

def cmd_inspect_save(args) -> int:
    path = Path(args.save) if args.save else default_save_path()
    if not path.exists():
        print(f"Save not found: {path}")
        return 1
    try:
        parsed = parse_save_text(path.read_text(encoding="utf-8"))
    except ValueError as exc:
        print(f"Invalid save: {exc}")
        return 1
    if args.json:
        emit_json({"path": str(path), "summary": summarize_save(parsed), "save": parsed})
        return 0
    summary = summarize_save(parsed)
    print(f"Save: {path}")
    print(f"  campaign: {summary.get('campaign') or '(none)'}")
    print(f"  format: v{summary['format_version']}  player: {summary['player']}  "
          f"calendar: {summary['year']} {summary['season']}  result: {summary['result']}")
    print(f"  treasuries: {summary['treasuries']}  provinces: {summary['provinces']}  "
          f"armies: {summary['armies']}  characters: {summary['characters']}")
    for army in parsed["armies"]:
        extra = []
        if "companies" in army:
            extra.append("companies=" + ",".join(str(x) for x in army["companies"]))
        if "roster" in army:
            extra.append("roster=" + ",".join(f"{key}={value}" for key, value in army["roster"].items()))
        if army.get("siege_target", -1) >= 0:
            extra.append(f"siege={army['siege_target']}")
        print(f"  army: {army.get('name', '?')}  faction={army['faction']}  str={army['strength']}  "
              f"prov={army['province']}  moves={army['moves']}  cmd={army['command']}  "
              f"general={army.get('general', '?')}" + ("  " + " ".join(extra) if extra else ""))
    for province in parsed["provinces"]:
        if province.get("build_type", -1) >= 0 or any(province.get(k, 0) for k in ("market", "walls", "barracks")):
            print(f"  province {province['id']}: owner={province['owner']} garrison={province['garrison']} "
                  f"M={province.get('market', 0)} W={province.get('walls', 0)} B={province.get('barracks', 0)}")
    return 0


def _slug_ok(slug: str) -> bool:
    return bool(re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,63}", slug))


def _mod_manifest(slug: str, title: str, version: str) -> dict:
    return {
        "schema_version": 1,
        "id": slug,
        "title": title,
        "version": "0.1.0",
        "engine_version": f">={version} <2.0.0",
        "description": "A new The Italian Wars mod. Edit data/scenario.json, assets/ and scripts/ (Squirrel API 1).",
        "authors": [],
        "license": "CC BY-NC-SA 4.0",
        "dependencies": [],
        "data": ["data"],
        "assets": ["assets"],
        "scripts": ["scripts"],
        "script_api": 1,
        "provenance": {"assets": "Describe the source/licence of each asset here."},
        "experimental": True,
    }


def scaffold_mod(root: Path, slug: str, title: str, version: str | None = None) -> Path:
    if not _slug_ok(slug):
        raise ValueError("mod id must be lowercase letters, digits, '_' or '-' (max 64)")
    version = version or version_from_cmake()
    mod = root / "mods" / slug
    if mod.exists():
        raise ValueError(f"mod already exists: {mod}")
    (mod / "data").mkdir(parents=True)
    (mod / "assets").mkdir()
    (mod / "scripts").mkdir()
    manifest = _mod_manifest(slug, title, version)
    (mod / "mod.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    base_scenario = root / "assets" / "data" / "italy_1508.json"
    if base_scenario.is_file():
        shutil.copy2(base_scenario, mod / "data" / "scenario.json")
    (mod / "data" / "README.md").write_text(
        "# Data\n\nContent data files for this mod. `scenario.json` is a copy of the Phase 1 base "
        "scenario and can be passed to the game with `--scenario <path>`; the full engine mod loader is "
        "planned. See docs/plans/MODDING_PLAN.md.\n", encoding="utf-8")
    (mod / "assets" / "README.md").write_text(
        "# Assets\n\nOnly original, open-licence or otherwise legally usable assets. Files here overlay the base "
        "fonts/UI/audio per file (assets/fonts, assets/ui, assets/audio). Record provenance in mod.json. "
        "No Total War/REX/M2EX assets.\n", encoding="utf-8")
    sample_events = ROOT / "tools" / "iw_examples" / "sample-mod" / "scripts" / "events.nut"
    if sample_events.is_file():
        shutil.copy2(sample_events, mod / "scripts" / "events.nut")
    (mod / "scripts" / "README.md").write_text(
        "# Scripts\n\nSquirrel event scripts (.nut) live here. API 1 hooks: on_scenario_start(), on_turn_end(). "
        "See docs/SCRIPTING.md. Script state is not saved; derive behavior from game state.\n", encoding="utf-8")
    (mod / "README.md").write_text(
        f"# {title}\n\nMod id: `{slug}`\n\nThis scaffold was created by `tools/iwmod.py new-mod`. "
        "Validate it with `python3 tools/iwmod.py validate-mod mods/{slug}` and run it with "
        "`python3 tools/iwmod.py run -- --mod mods/{slug}` (Phase 3A/3B: data/scenario.json, the assets/ "
        "overlay, dependency load order and Squirrel scripts (API 1) are supported). See docs/plans/MODDING_PLAN.md and docs/SCRIPTING.md.\n", encoding="utf-8")
    return mod


def cmd_new_mod(args) -> int:
    try:
        mod = scaffold_mod(ROOT, args.slug, args.title, args.version)
    except ValueError as exc:
        print(f"new-mod: {exc}")
        return 1
    print(f"Created mod scaffold: {mod}")
    print("Note: mod data, asset overlay, dependency load order and Squirrel scripts (API 1) are available (--mod).")
    print(f"Next: python3 tools/iwmod.py validate-mod {mod.relative_to(ROOT)}")
    print(f"      python3 tools/iwmod.py run -- --mod {mod.relative_to(ROOT)}")
    return 0


def _version_tuple(text: str) -> tuple[int, ...] | None:
    if not re.fullmatch(r"[0-9]+(\.[0-9]+)*", text or ""):
        return None
    return tuple(int(part) for part in text.split("."))


def engine_version_ok(expr: str, version: str) -> tuple[bool, str]:
    """Minimal range parser: space-separated tokens like >=1.11.0 <2.0.0 or =1.11.0."""
    if not expr or not expr.strip():
        return False, "empty engine_version"
    current = _version_tuple(version)
    if current is None:
        return False, "engine version not parseable"
    for token in expr.split():
        match = re.fullmatch(r"(>=|<=|>|<|=)?([0-9]+(?:\.[0-9]+)*)", token)
        if not match:
            return False, f"cannot parse engine_version token {token!r}"
        op = match.group(1) or "="
        target = _version_tuple(match.group(2))
        if target is None:
            return False, f"bad version {match.group(2)!r}"
        width = max(len(current), len(target))
        a = current + (0,) * (width - len(current))
        b = target + (0,) * (width - len(target))
        ok = {">=": a >= b, "<=": a <= b, ">": a > b, "<": a < b, "=": a == b}[op]
        if not ok:
            return False, f"{version} does not satisfy {expr}"
    return True, "ok"


def validate_mod(manifest_path: Path, engine_version: str | None = None) -> dict:
    engine_version = engine_version or version_from_cmake()
    errors: list[str] = []
    warnings: list[str] = []
    manifest_file = manifest_path / "mod.json" if manifest_path.is_dir() else manifest_path
    mod_dir = manifest_file.parent
    if not manifest_file.is_file():
        return {"ok": False, "errors": [f"manifest not found: {manifest_file}"], "warnings": [], "manifest": str(manifest_file)}
    try:
        manifest = json.loads(manifest_file.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        return {"ok": False, "errors": [f"mod.json is not valid JSON: {exc}"], "warnings": [], "manifest": str(manifest_file)}
    if not isinstance(manifest, dict):
        return {"ok": False, "errors": ["mod.json must be a JSON object"], "warnings": [], "manifest": str(manifest_file)}
    required = ["schema_version", "id", "title", "version", "engine_version", "license"]
    for key in required:
        if key not in manifest:
            errors.append(f"missing required field: {key}")
    schema = manifest.get("schema_version")
    if schema != 1:
        errors.append(f"schema_version must be 1 (got {schema!r})")
    slug = manifest.get("id", "")
    if isinstance(slug, str) and not _slug_ok(slug):
        errors.append("id must be lowercase letters/digits/_/- (max 64)")
    if not isinstance(manifest.get("title"), str) or not manifest.get("title", "").strip():
        errors.append("title must be a non-empty string")
    if not isinstance(manifest.get("version"), str) or not _version_tuple(manifest.get("version", "")):
        errors.append("version must be numeric-dotted (e.g. 0.1.0)")
    if isinstance(manifest.get("engine_version"), str):
        ok, message = engine_version_ok(manifest["engine_version"], engine_version)
        if not ok:
            errors.append("engine_version: " + message)
    script_api = manifest.get("script_api", 1)
    if not isinstance(script_api, int) or isinstance(script_api, bool) or script_api != 1:
        errors.append("script_api must be 1 (the current Squirrel API)")
    for field in ("data", "assets", "scripts"):
        if field in ("data", "assets") and field not in manifest:
            errors.append(f"missing required field: {field}")
        values = manifest.get(field, [])
        if not isinstance(values, list) or not all(isinstance(v, str) for v in values):
            errors.append(f"{field} must be a list of relative path strings")
            continue
        for value in values:
            candidate = (mod_dir / value).resolve()
            try:
                candidate.relative_to(mod_dir.resolve())
            except ValueError:
                errors.append(f"{field} path escapes the mod directory: {value}")
                continue
            if not candidate.exists():
                errors.append(f"{field} path does not exist: {value}")
    for dep in manifest.get("dependencies", []) or []:
        if not isinstance(dep, (str, dict)):
            errors.append("dependencies entries must be mod id strings or objects")
    if not manifest.get("license"):
        errors.append("license must be declared")
    if manifest.get("experimental") is True:
        warnings.append("mod is marked experimental")
    if manifest.get("scripts") and manifest.get("script_api", 1) == 1:
        warnings.append("scripts are loaded with Squirrel API 1 (on_scenario_start/on_turn_end); script state is not saved")
    if manifest.get("dependencies"):
        warnings.append("dependencies are ordered by the engine; pass them with --mod or place them in sibling folders (or mods/<id>) so they can be found")
    data_dir = mod_dir / "data"
    has_scenario = (data_dir / "scenario.json").is_file()
    has_patches = (data_dir / "patches").is_dir() and any((data_dir / "patches").glob("*.json"))
    has_campaigns = (data_dir / "campaigns").is_dir() and any((data_dir / "campaigns").glob("*.json"))
    if not (has_scenario or has_patches or has_campaigns):
        errors.append("mod needs data/scenario.json, data/patches/*.json or data/campaigns/*.json")
    if data_dir.is_dir():
        for path in sorted(data_dir.rglob("*.json")):
            try:
                json.loads(path.read_text(encoding="utf-8"))
            except json.JSONDecodeError as exc:
                errors.append(f"invalid JSON in {path.relative_to(mod_dir)}: {exc}")
    return {"ok": not errors, "errors": errors, "warnings": warnings, "manifest": str(manifest_file),
            "id": manifest.get("id"), "version": manifest.get("version"), "engine_version": manifest.get("engine_version")}


def cmd_validate_mod(args) -> int:
    report = validate_mod(Path(args.path), args.engine_version)
    if args.json:
        emit_json(report)
    else:
        for err in report["errors"]:
            print("ERROR: " + err)
        for warn in report["warnings"]:
            print("WARN: " + warn)
        print("Mod valid." if report["ok"] else "Mod invalid.")
    return 0 if report["ok"] else 1


# --------------------------------------------------------------------------
# Commands: capabilities, gui, main
# --------------------------------------------------------------------------

def validate_scenario(path: Path) -> dict:
    errors: list[str] = []
    warnings: list[str] = []
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except OSError as exc:
        return {"ok": False, "errors": [f"cannot read scenario: {exc}"], "warnings": []}
    except json.JSONDecodeError as exc:
        return {"ok": False, "errors": [f"scenario is not valid JSON: {exc}"], "warnings": []}
    if not isinstance(data, dict):
        return {"ok": False, "errors": ["scenario must be a JSON object"], "warnings": []}
    if data.get("schema_version") != 1:
        errors.append("schema_version must be 1")
    for key in ("id", "title"):
        if not isinstance(data.get(key), str) or not data.get(key, "").strip():
            errors.append(f"{key} must be a non-empty string")
        elif key == "id":
            value = data[key]
            if len(value) > 64 or any(not (ch.isascii() and (ch.isalnum() or ch in "_-.")) for ch in value):
                errors.append("id must be 1-64 characters of letters, digits, '_', '-' or '.' (no spaces)")
        elif len(data[key]) > 80 or any(ord(ch) < 32 or ch in "|\x7f" for ch in data[key]):
            errors.append("title must be at most 80 characters and free of pipes/control characters")
    for key in ("year", "season", "starting_treasury"):
        if not isinstance(data.get(key), int) or isinstance(data.get(key), bool):
            errors.append(f"{key} must be an integer")
    if isinstance(data.get("year"), int) and data["year"] < 1:
        errors.append("year must be at least 1")
    if isinstance(data.get("season"), int) and not 0 <= data["season"] <= 3:
        errors.append("season must be 0-3")
    if isinstance(data.get("starting_treasury"), int) and data["starting_treasury"] < 0:
        errors.append("starting_treasury must not be negative")
    # v1.40: the map definition (JSON + PNG grids) supplies map size, province
    # ids and count; provinces, powers, companies and buildings have no cap.
    map_ids: list[str] = []
    map_dims = (160, 160)
    map_ref = data.get("map", "maps/italy_1508")
    if not isinstance(map_ref, str) or not map_ref.strip():
        errors.append("map must be a non-empty reference to a map directory or map.json")
    else:
        candidates = [path.parent / map_ref, path.parent / ".." / map_ref, Path.cwd() / "assets" / "data" / map_ref,
                      ROOT / "assets" / "data" / map_ref]
        map_file = None
        for candidate in candidates:
            if candidate.is_dir():
                candidate = candidate / "map.json"
            if candidate.is_file():
                map_file = candidate
                break
        if map_file is None:
            errors.append(f"map {map_ref!r} was not found (expected map.json next to the scenario or under assets/data)")
        else:
            try:
                map_data = json.loads(map_file.read_text(encoding="utf-8"))
                map_ids = [str(x) for x in map_data.get("province_ids", [])]
                map_dims = (int(map_data.get("width", 0)), int(map_data.get("height", 0)))
                map_id = map_data.get("id", "")
                if (not isinstance(map_id, str) or not 1 <= len(map_id) <= 64 or
                        any(not (ch.isascii() and (ch.isalnum() or ch in "_-.")) for ch in map_id)):
                    errors.append(f"map {map_ref!r}: id must be 1-64 characters of letters, digits, '_', '-' or '.'")
                if not map_ids:
                    errors.append(f"map {map_ref!r}: province_ids must be non-empty")
                if map_dims[0] < 1 or map_dims[1] < 1:
                    errors.append(f"map {map_ref!r}: width and height must be positive")
            except (OSError, ValueError, TypeError) as exc:
                errors.append(f"map {map_ref!r} could not be read: {exc}")
    province_count = len(map_ids) if map_ids else 12
    powers = data.get("powers")
    if not isinstance(powers, list) or len(powers) < 2:
        errors.append("powers must be an array of at least 2 powers")
        powers = powers if isinstance(powers, list) else []
    seen_ids: set[str] = set()
    seen_capitals: set[int] = set()
    for index, power in enumerate(powers):
        where = f"powers[{index}]"
        if not isinstance(power, dict):
            errors.append(f"{where} must be an object")
            continue
        for key in ("id", "name", "army_name", "seat"):
            if not isinstance(power.get(key), str) or not power.get(key, "").strip():
                errors.append(f"{where}.{key} must be a non-empty string")
        if isinstance(power.get("id"), str) and power["id"]:
            if len(power["id"]) > 64 or any(not (ch.isascii() and (ch.isalnum() or ch in "_-.")) for ch in power["id"]):
                errors.append(f"{where}.id must be 1-64 characters of letters, digits, '_', '-' or '.'")
            if power["id"] in seen_ids:
                errors.append(f"{where}.id duplicates {power['id']!r}")
            seen_ids.add(power["id"])
        for key, limit in (("name", 64), ("army_name", 64), ("seat", 64)):
            value = power.get(key)
            if isinstance(value, str) and (len(value) > limit or any(ord(ch) < 32 or ch in "|\x7f" for ch in value)):
                errors.append(f"{where}.{key} must be at most {limit} characters and free of pipes/control characters")
        for key, lo, hi in (("capital_province", 0, max(0, province_count - 1)), ("starting_strength", 1, 14),
                            ("starting_provinces", 1, max(1, province_count))):
            value = power.get(key)
            if not isinstance(value, int) or isinstance(value, bool):
                errors.append(f"{where}.{key} must be an integer")
            elif not lo <= value <= hi:
                errors.append(f"{where}.{key} must be {lo}-{hi}")
        if isinstance(power.get("capital_province"), int):
            if power["capital_province"] in seen_capitals:
                errors.append(f"{where}.capital_province {power['capital_province']} is duplicated")
            seen_capitals.add(power["capital_province"])
        color = power.get("color")
        if not isinstance(color, list) or len(color) != 3 or not all(isinstance(c, int) and 0 <= c <= 255 for c in color):
            errors.append(f"{where}.color must be three integers 0-255")
        tags = power.get("taglines")
        if not isinstance(tags, list) or len(tags) != 3 or not all(isinstance(t, str) and t for t in tags):
            errors.append(f"{where}.taglines must be three non-empty strings")
        elif any(len(t) > 80 or any(ord(ch) < 32 or ch in "|\x7f" for ch in t) for t in tags):
            errors.append(f"{where}.taglines entries must be at most 80 characters and free of pipes/control characters")
    provinces = data.get("provinces")
    if not isinstance(provinces, list) or len(provinces) != province_count:
        errors.append(f"provinces must be an array of exactly {province_count} provinces (the map defines {province_count})")
        provinces = provinces if isinstance(provinces, list) else []
    province_ids: set[str] = set()
    province_owner: list[str] = []
    owner_counts: dict[str, int] = {pid: 0 for pid in seen_ids}
    for index, province in enumerate(provinces):
        where = f"provinces[{index}]"
        if not isinstance(province, dict):
            errors.append(f"{where} must be an object")
            province_owner.append("")
            continue
        for key in ("id", "name", "settlement", "owner"):
            if not isinstance(province.get(key), str) or not province.get(key, "").strip():
                errors.append(f"{where}.{key} must be a non-empty string")
        pid = province.get("id")
        if isinstance(pid, str) and pid:
            if pid in province_ids:
                errors.append(f"{where}.id duplicates {pid!r}")
            province_ids.add(pid)
            if map_ids and index < len(map_ids) and pid != map_ids[index]:
                errors.append(f"{where}.id must match map province_ids[{index}] ({map_ids[index]!r})")
        owner = province.get("owner")
        if isinstance(owner, str):
            province_owner.append(owner)
            if owner not in seen_ids:
                errors.append(f"{where}.owner {owner!r} is not a power id")
            else:
                owner_counts[owner] += 1
        else:
            province_owner.append("")
        if "river" in province:
            river = province["river"]
            if not isinstance(river, str) or len(river) > 32:
                errors.append(f"{where}.river must be a string of at most 32 characters")
        for key, lo, hi in (("income", 0, 1000), ("garrison", 0, 1000)):
            value = province.get(key)
            if not isinstance(value, int) or isinstance(value, bool):
                errors.append(f"{where}.{key} must be an integer")
            elif not lo <= value <= hi:
                errors.append(f"{where}.{key} must be {lo}-{hi}")
        seed = province.get("seed")
        if (not isinstance(seed, list) or len(seed) != 2 or
                not all(isinstance(c, int) and not isinstance(c, bool) and 0 <= c < 160 for c in seed)):
            errors.append(f"{where}.seed must be two integers 0-159")
        buildings = province.get("buildings")
        if not isinstance(buildings, dict):
            errors.append(f"{where}.buildings must be an object")
        else:
            for key, value in buildings.items():
                if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= 20:
                    errors.append(f"{where}.buildings.{key} must be an integer 0-20")
    for index, power in enumerate(powers):
        if not isinstance(power, dict):
            continue
        pid = power.get("id")
        count = owner_counts.get(pid, 0) if isinstance(pid, str) else 0
        declared = power.get("starting_provinces")
        if isinstance(declared, int) and count != declared:
            errors.append(f"powers[{index}].starting_provinces is {declared} but the provinces assign {count}")
        capital = power.get("capital_province")
        if isinstance(capital, int) and 0 <= capital < len(province_owner) and isinstance(pid, str):
            if province_owner[capital] != pid:
                errors.append(f"powers[{index}].capital_province {capital} is not owned by {pid!r}")
    building_types = data.get("building_types")
    if not isinstance(building_types, list) or len(building_types) < 1:
        errors.append("building_types must be an array of at least 1 building")
        building_types = building_types if isinstance(building_types, list) else []
    building_levels: dict[str, int] = {}
    seen_buildings: set[str] = set()
    for index, building in enumerate(building_types):
        where = f"building_types[{index}]"
        if not isinstance(building, dict):
            errors.append(f"{where} must be an object")
            continue
        building_id = building.get("id")
        if not isinstance(building_id, str) or not building_id.strip() or len(building_id) > 64:
            errors.append(f"{where}.id must be a non-empty string of at most 64 characters")
        elif any(ch in building_id for ch in ",|\x7f") or any(ord(ch) < 32 for ch in building_id):
            errors.append(f"{where}.id must not contain commas, pipes or control characters")
        elif building_id in seen_buildings:
            errors.append(f"{where}.id duplicates {building_id!r}")
        else:
            seen_buildings.add(building_id)
        if not isinstance(building.get("name"), str) or not building.get("name", "").strip():
            errors.append(f"{where}.name must be a non-empty string")
        if "description" in building and not isinstance(building["description"], str):
            errors.append(f"{where}.description must be a string")
        lengths: list[int] = []
        for key in ("costs", "turns"):
            values = building.get(key)
            if not isinstance(values, list) or not 1 <= len(values) <= 20:
                errors.append(f"{where}.{key} must be an array of 1-20 integers")
                lengths.append(-1)
                continue
            lengths.append(len(values))
            if not all(isinstance(v, int) and not isinstance(v, bool) for v in values):
                errors.append(f"{where}.{key} must be integers")
            elif key == "costs" and not all(0 <= v <= 100000 for v in values):
                errors.append(f"{where}.costs must be 0-100000")
            elif key == "turns" and not all(1 <= v <= 100 for v in values):
                errors.append(f"{where}.turns must be 1-100")
        if len(lengths) == 2 and lengths[0] != lengths[1]:
            errors.append(f"{where}.costs and turns must have the same length")
        max_level = lengths[0] if lengths and lengths[0] > 0 else 1
        if isinstance(building_id, str) and building_id:
            building_levels[building_id] = max_level
        for key in ("income_per_level", "defence_per_level", "recruitment_discount_per_level"):
            if key in building:
                value = building.get(key)
                if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= 100:
                    errors.append(f"{where}.{key} must be an integer 0-100")
        if "fortification_per_level" in building:
            value = building.get("fortification_per_level")
            if not isinstance(value, int) or isinstance(value, bool) or value not in (0, 1):
                errors.append(f"{where}.fortification_per_level must be 0 or 1")
        if "recruitment_unlock_level" in building:
            value = building.get("recruitment_unlock_level")
            if not isinstance(value, int) or isinstance(value, bool) or not 0 <= value <= max_level:
                errors.append(f"{where}.recruitment_unlock_level must be 0 to the maximum level")
    for index, province in enumerate(provinces):
        if not isinstance(province, dict) or not isinstance(province.get("buildings"), dict):
            continue
        for key, value in province["buildings"].items():
            if key not in building_levels:
                errors.append(f"provinces[{index}].buildings.{key} is not a building id")
            elif isinstance(value, int) and not isinstance(value, bool) and value > building_levels[key]:
                errors.append(f"provinces[{index}].buildings.{key} must be 0-{building_levels[key]}")

    trait_names: set[str] = set()
    ancillary_names: set[str] = set()
    builtin_traits = ["Bold", "Cautious", "Drillmaster", "Sickly", "Pious"]
    builtin_ancillaries = ["Warhorse", "Spyglass", "Chronicler", "Reliquary"]

    def unsafe_name(value, comma: bool = False) -> bool:
        return any(ord(ch) < 32 or ch in "|\x7f" or (comma and ch == ",") for ch in value)

    def validate_effects(key: str, names: set[str], builtin: list[str]) -> None:
        entries = data.get(key)
        if entries is None:
            warnings.append(f"{key} is absent; the built-in character effects will be used")
            names.update(builtin)
            return
        if not isinstance(entries, list):
            errors.append(f"{key} must be an array")
            return
        for index, entry in enumerate(entries):
            where = f"{key}[{index}]"
            if not isinstance(entry, dict):
                errors.append(f"{where} must be an object")
                continue
            name = entry.get("name")
            if not isinstance(name, str) or not name.strip() or len(name) > 64:
                errors.append(f"{where}.name must be a non-empty string of at most 64 characters")
            elif unsafe_name(name, True):
                errors.append(f"{where}.name must not contain commas, pipes or control characters")
            elif name in names:
                errors.append(f"{where}.name duplicates {name!r}")
            else:
                names.add(name)
            if "description" in entry and not isinstance(entry["description"], str):
                errors.append(f"{where}.description must be a string")
            for effect_key, lo, hi in (("command", -10, 10), ("morale", -20, 20)):
                if effect_key in entry:
                    value = entry[effect_key]
                    if not isinstance(value, int) or isinstance(value, bool) or not lo <= value <= hi:
                        errors.append(f"{where}.{effect_key} must be an integer {lo}-{hi}")

    validate_effects("traits", trait_names, builtin_traits)
    validate_effects("ancillaries", ancillary_names, builtin_ancillaries)
    pools = data.get("name_pools")
    if pools is not None:
        if not isinstance(pools, dict):
            errors.append("name_pools must be an object")
        else:
            for key in ("male", "female"):
                values = pools.get(key)
                if not isinstance(values, list) or not values or not all(isinstance(v, str) and v for v in values):
                    errors.append(f"name_pools.{key} must be a non-empty array of non-empty strings")
                elif any(len(v) > 64 or unsafe_name(v) for v in values):
                    errors.append(f"name_pools.{key} entries must be at most 64 characters and free of pipes/control characters")
    rules = data.get("trait_rules")
    if rules is not None:
        if not isinstance(rules, list):
            errors.append("trait_rules must be an array")
        else:
            seen_rule_commands: set[int] = set()
            for index, rule in enumerate(rules):
                where = f"trait_rules[{index}]"
                if not isinstance(rule, dict):
                    errors.append(f"{where} must be an object")
                    continue
                command = rule.get("command")
                if not isinstance(command, int) or isinstance(command, bool) or not 1 <= command <= 5:
                    errors.append(f"{where}.command must be an integer 1-5")
                elif command in seen_rule_commands:
                    errors.append(f"{where}.command duplicates {command}")
                else:
                    seen_rule_commands.add(command)
                for key, known in (("traits", trait_names), ("ancillaries", ancillary_names)):
                    values = rule.get(key)
                    if values is None:
                        continue
                    if not isinstance(values, list) or not all(isinstance(v, str) for v in values):
                        errors.append(f"{where}.{key} must be an array of strings")
                        continue
                    seen_values: set[str] = set()
                    for value in values:
                        if value not in known:
                            errors.append(f"{where}.{key} references unknown name {value!r}")
                        elif value in seen_values:
                            errors.append(f"{where}.{key} duplicates reference {value!r}")
                        else:
                            seen_values.add(value)
    characters = data.get("characters")
    if characters is None:
        base_power_layout = (
            isinstance(powers, list) and len(powers) == 4 and
            [p.get("id") for p in powers if isinstance(p, dict)] == ["france", "venice", "papal_states", "spain"])
        if not base_power_layout:
            errors.append("characters is required when powers are not the four base powers in base order")
        else:
            warnings.append("characters is absent; the built-in family templates will seed the campaign")
    elif not isinstance(characters, list):
        errors.append("characters must be an array")
    else:
        for index, character in enumerate(characters):
            where = f"characters[{index}]"
            if not isinstance(character, dict):
                errors.append(f"{where} must be an object")
                continue
            if not isinstance(character.get("name"), str) or not character.get("name", "").strip():
                errors.append(f"{where}.name must be a non-empty string")
            elif len(character["name"]) > 96 or unsafe_name(character["name"]):
                errors.append(f"{where}.name must be at most 96 characters and free of pipes/control characters")
            faction = character.get("faction")
            if not isinstance(faction, str) or faction not in seen_ids:
                errors.append(f"{where}.faction must be a power id")
            birth_year = character.get("birth_year")
            if not isinstance(birth_year, int) or isinstance(birth_year, bool) or not 1 <= birth_year <= 3000:
                errors.append(f"{where}.birth_year must be an integer 1-3000")
            command = character.get("command")
            if not isinstance(command, int) or isinstance(command, bool) or not 0 <= command <= 5:
                errors.append(f"{where}.command must be an integer 0-5")
            for key in ("can_command", "female"):
                if not isinstance(character.get(key), bool):
                    errors.append(f"{where}.{key} must be a boolean")
            for key in ("father", "mother", "spouse"):
                value = character.get(key)
                if not isinstance(value, int) or isinstance(value, bool) or not -1 <= value < len(characters) or value == index:
                    errors.append(f"{where}.{key} must be a character index or -1")
            children = character.get("children")
            if not isinstance(children, list) or not all(isinstance(c, int) and not isinstance(c, bool) and 0 <= c < len(characters) and c != index for c in children):
                errors.append(f"{where}.children must be a list of character indexes")
            for key, known in (("traits", trait_names), ("ancillaries", ancillary_names)):
                if key not in character:
                    continue
                values = character[key]
                if not isinstance(values, list) or not all(isinstance(v, str) for v in values):
                    errors.append(f"{where}.{key} must be an array of strings")
                    continue
                seen_values: set[str] = set()
                for value in values:
                    if value not in known:
                        errors.append(f"{where}.{key} references unknown name {value!r}")
                    elif value in seen_values:
                        errors.append(f"{where}.{key} duplicates reference {value!r}")
                    else:
                        seen_values.add(value)
    if isinstance(characters, list) and isinstance(data.get("year"), int):
        for index, character in enumerate(characters):
            if isinstance(character, dict) and isinstance(character.get("birth_year"), int) and character["birth_year"] > data["year"]:
                errors.append(f"characters[{index}].birth_year must not be after the campaign year {data['year']}")
    companies = data.get("companies")
    if companies is None:
        warnings.append("companies is absent; the built-in base company stats will be used")
    elif not isinstance(companies, list) or len(companies) < 1:
        errors.append("companies must be an array of at least 1 company")
    else:
        company_count = len(companies)
        share_sum = 0.0
        seen_companies: set[str] = set()
        pending_matchups: list[tuple[str, object]] = []
        for index, company in enumerate(companies):
            where = f"companies[{index}]"
            if not isinstance(company, dict):
                errors.append(f"{where} must be an object")
                continue
            company_id = company.get("id")
            if not isinstance(company_id, str) or not company_id:
                errors.append(f"{where}.id must be a non-empty string")
            else:
                if len(company_id) > 64 or any(not (ch.isascii() and (ch.isalnum() or ch in "_-.")) for ch in company_id):
                    errors.append(f"{where}.id must be 1-64 characters of letters, digits, '_', '-' or '.'")
                if company_id in seen_companies:
                    errors.append(f"{where}.id duplicates {company_id!r}")
                seen_companies.add(company_id)
            for key, limit in (("name", 64), ("short_name", 24), ("unit_name", 64)):
                value = company.get(key)
                if not isinstance(value, str) or not value.strip() or len(value) > limit:
                    errors.append(f"{where}.{key} must be a non-empty string of at most {limit} characters")
                elif any(ord(ch) < 32 or ch in "|\x7f" for ch in value):
                    errors.append(f"{where}.{key} must not contain pipes or control characters")
            if "description" in company:
                description = company.get("description")
                if not isinstance(description, str) or not description.strip() or len(description) > 1200:
                    errors.append(f"{where}.description must be a non-empty string of at most 1200 characters")
                elif any(ord(ch) < 32 or ch in "|\x7f" for ch in description):
                    errors.append(f"{where}.description must not contain pipes or control characters")
            battle_type = company.get("battle_type")
            if battle_type is None:
                if company_id not in ("pikes", "swords", "crossbows", "cavalry"):
                    errors.append(f"{where}.battle_type is required for a non-legacy company")
            elif battle_type not in ("pikes", "swords", "crossbows", "cavalry"):
                errors.append(f"{where}.battle_type must be pikes, swords, crossbows or cavalry")
            cost = company.get("recruit_cost")
            if not isinstance(cost, int) or isinstance(cost, bool) or not 0 <= cost <= 1000:
                errors.append(f"{where}.recruit_cost must be an integer 0-1000")
            share = company.get("default_share")
            if not isinstance(share, (int, float)) or isinstance(share, bool) or not 0 <= share <= 1:
                errors.append(f"{where}.default_share must be a number 0-1")
            else:
                share_sum += float(share)
            for key, lo, hi in (("speed", 0, 20), ("melee_dps", 0, 20), ("ranged_dps", 0, 20),
                                ("range", 0, 100), ("reload", 0, 20), ("morale", 0, 100), ("charge", 0, 5)):
                value = company.get(key)
                if not isinstance(value, (int, float)) or isinstance(value, bool) or not lo <= value <= hi:
                    errors.append(f"{where}.{key} must be a number {lo}-{hi}")
            matchup = company.get("matchup")
            if isinstance(matchup, list):
                if len(matchup) == 0:
                    errors.append(f"{where}.matchup array must contain at least one entry")
                elif len(matchup) > company_count:
                    errors.append(f"{where}.matchup must not have more entries than companies ({company_count})")
                elif not all(isinstance(v, (int, float)) and not isinstance(v, bool) and 0 <= v <= 10 for v in matchup):
                    errors.append(f"{where}.matchup entries must be numbers 0-10")
            elif isinstance(matchup, dict):
                pending_matchups.append((where, matchup))
                for target, value in matchup.items():
                    if not isinstance(value, (int, float)) or isinstance(value, bool) or not 0 <= value <= 10:
                        errors.append(f"{where}.matchup.{target} must be a number 0-10")
            else:
                errors.append(f"{where}.matchup must be an array or an object")
        for where, matchup in pending_matchups:
            for target in matchup:
                if target not in seen_companies:
                    errors.append(f"{where}.matchup references unknown company {target!r}")
        if share_sum <= 0:
            errors.append("companies default_share values must sum to more than 0")
    warnings.append("this scenario format supports any number of powers, provinces, company types and building types through data; map geometry, map size, river courses and province seeds/palettes are data files (map.json + PNG grids). Map images and full geometry are validated by the engine loaders, not this JSON validator.")
    return {"ok": not errors, "errors": errors, "warnings": warnings, "path": str(path),
            "id": data.get("id"), "year": data.get("year"),
            "powers": [p.get("id") for p in powers if isinstance(p, dict)],
            "provinces": [p.get("id") for p in provinces if isinstance(p, dict)],
            "building_types": [b.get("id") for b in building_types if isinstance(b, dict)],
            "characters": len(characters) if isinstance(characters, list) else None,
            "companies": [c.get("id") for c in companies if isinstance(c, dict)] if isinstance(companies, list) else None}


def cmd_validate_scenario(args) -> int:
    report = validate_scenario(Path(args.path))
    if args.json:
        emit_json(report)
    else:
        for err in report["errors"]:
            print("ERROR: " + err)
        for warn in report["warnings"]:
            print("WARN: " + warn)
        print("Scenario valid." if report["ok"] else "Scenario invalid.")
    return 0 if report["ok"] else 1


def cmd_capabilities(args) -> int:
    info = {
        "tool": "iwmod", "version": version_from_cmake(), "repo": str(ROOT),
        "commands": ["doctor", "status", "configure", "build", "test", "package", "run", "script-check",
                     "inspect-save", "storage", "new-mod", "validate-mod", "validate-scenario", "gui", "capabilities"],
        "save_versions": list(SAVE_VERSIONS),
        "script_api": 1,
        "exit_codes": {"0": "success", "1": "failure / invalid input", "2": "usage error"},
        "json_commands": ["doctor", "status", "storage", "inspect-save", "validate-mod", "validate-scenario", "capabilities"],
        "tools": {"cli": str(TOOLS / "iwmod.py"), "gui": str(TOOLS / "iwmod_gui.py"),
                  "mod_schema": str(TOOLS / "mod.schema.json"), "plans": str(PLANS / "README.md")},
        "notes": "Content/mod loading is planned; see docs/plans/MODDING_PLAN.md. No command pushes to git/GitHub.",
    }
    if args.json:
        emit_json(info)
    else:
        print("iwmod capabilities")
        print("  commands: " + ", ".join(info["commands"]))
        print("  save versions: 1-" + str(SAVE_VERSIONS[-1]))
        print("  CLI: " + info["tools"]["cli"])
        print("  GUI: " + info["tools"]["gui"])
    return 0


def cmd_gui(args) -> int:
    gui = TOOLS / "iwmod_gui.py"
    return subprocess.call([sys.executable, str(gui)])


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="iwmod", description="The Italian Wars — modder/build CLI (plan: docs/plans/TOOLS_PLAN.md)",
        epilog="Run with no command for help. GUI: python3 tools/iwmod_gui.py")
    parser.add_argument("--version", action="version", version=f"iwmod {version_from_cmake()}")
    sub = parser.add_subparsers(dest="command")
    p = sub.add_parser("doctor", help="check the toolchain, disk and build dirs")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_doctor)
    p = sub.add_parser("status", help="show version, git, builds, dist and save state")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_status)
    p = sub.add_parser("configure", help="configure a Linux or Windows CMake build dir")
    p.add_argument("--target", choices=["linux", "windows", "both"], default="linux")
    p.add_argument("--dry-run", action="store_true")
    p.set_defaults(func=cmd_configure)
    p = sub.add_parser("build", help="build the game")
    p.add_argument("--target", choices=["linux", "windows", "both"], default="linux")
    p.add_argument("--jobs", type=int, default=0)
    p.add_argument("--dry-run", action="store_true")
    p.set_defaults(func=cmd_build)
    p = sub.add_parser("test", help="run the headless ctest suite (build-release)")
    p.set_defaults(func=cmd_test)
    p = sub.add_parser("package", help="build, test and write source/Linux/Windows archives + SHA256SUMS")
    p.add_argument("--skip-build", action="store_true")
    p.add_argument("--skip-tests", action="store_true")
    p.add_argument("--jobs", type=int, default=0)
    p.set_defaults(func=cmd_package)
    p = sub.add_parser("script-check", help="compile/validate Squirrel scripts for the given mods (no window)")
    p.add_argument("--mod", dest="mods", action="append", default=[], help="mod folder (repeatable, in load order)")
    p.set_defaults(func=cmd_script_check)
    p = sub.add_parser("run", help="run the built Linux game")
    p.add_argument("extra", nargs=argparse.REMAINDER)
    p.set_defaults(func=cmd_run)
    p = sub.add_parser("inspect-save", help="parse and summarise a campaign save")
    p.add_argument("save", nargs="?")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_inspect_save)
    p = sub.add_parser("storage", help="report disk, /tmp and repo sizes")
    p.add_argument("--json", action="store_true")
    p.add_argument("--clean-safe", action="store_true", help="remove only owned /tmp audit/night paths")
    p.set_defaults(func=cmd_storage)
    p = sub.add_parser("new-mod", help="scaffold mods/<id> with a manifest (loader is planned)")
    p.add_argument("name")
    p.add_argument("--id", dest="slug", default=None)
    p.add_argument("--version", default=None, help="engine version range target (default current)")
    p.set_defaults(func=cmd_new_mod)
    p = sub.add_parser("validate-mod", help="validate a mod manifest/data scaffold")
    p.add_argument("path")
    p.add_argument("--json", action="store_true")
    p.add_argument("--engine-version", default=None)
    p.set_defaults(func=cmd_validate_mod)
    p = sub.add_parser("validate-scenario", help="validate a Phase 1 scenario/powers JSON file")
    p.add_argument("path")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_validate_scenario)
    p = sub.add_parser("gui", help="launch IW Mod Studio")
    p.set_defaults(func=cmd_gui)
    p = sub.add_parser("capabilities", help="machine-readable tool/command description")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_capabilities)
    return parser


def _slugify(name: str) -> str:
    slug = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")
    return slug[:64] or "new-mod"


def main(argv=None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    if not hasattr(args, "func"):
        parser.print_help()
        return 0
    if args.command == "new-mod":
        if not args.slug:
            args.slug = _slugify(args.name)
        if not args.version:
            args.version = version_from_cmake()
        args.title = args.name
    try:
        return int(args.func(args) or 0)
    except ToolError as exc:
        print(f"iwmod: {exc}")
        return 1
    except KeyboardInterrupt:
        print("interrupted")
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
