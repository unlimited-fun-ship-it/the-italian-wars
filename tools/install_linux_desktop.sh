#!/usr/bin/env bash
# Install the Linux build under ~/Games/italian-wars and create a desktop
# shortcut plus an application-menu entry. Safe to re-run.
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -x build-release/italian-wars ]; then
    BIN="build-release/italian-wars"
elif [ -x build/italian-wars ]; then
    BIN="build/italian-wars"
else
    echo "No Linux build found; building build-release..."
    cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
    cmake --build build-release -j"$(nproc)"
    BIN="build-release/italian-wars"
fi

DEST="$HOME/Games/italian-wars"
mkdir -p "$DEST"
cp -f "$BIN" "$DEST/italian-wars"
chmod +x "$DEST/italian-wars"
rm -rf "$DEST/assets"
cp -r assets "$DEST/assets"
cp -f README.md LICENSE THIRD_PARTY_NOTICES.md RELEASE_NOTES.md "$DEST/" 2>/dev/null || true

DESKTOP_DIR="$(xdg-user-dir DESKTOP 2>/dev/null || true)"
if [ -z "$DESKTOP_DIR" ] || [ ! -d "$DESKTOP_DIR" ]; then
    DESKTOP_DIR="$HOME/Desktop"
fi
mkdir -p "$HOME/.local/share/applications"
mkdir -p "$DESKTOP_DIR"

ENTRY="$HOME/.local/share/applications/the-italian-wars.desktop"
cat > "$ENTRY" <<DESKTOP
[Desktop Entry]
Version=1.0
Type=Application
Name=The Italian Wars
Comment=An original 3D historical grand-strategy game set in Italy, 1508
Exec=$DEST/italian-wars
Path=$DEST
Icon=$DEST/assets/ui/game_icon.png
Terminal=false
Categories=Game;StrategyGame;
StartupWMClass=italian-wars
DESKTOP
chmod +x "$ENTRY"
cp -f "$ENTRY" "$DESKTOP_DIR/the-italian-wars.desktop"
chmod +x "$DESKTOP_DIR/the-italian-wars.desktop"
# Cinnamon/Nemo and some GNOME setups only launch a desktop file after it is
# marked trusted; this is harmless where unsupported.
gio set "$DESKTOP_DIR/the-italian-wars.desktop" metadata::trusted true 2>/dev/null || true
update-desktop-database "$HOME/.local/share/applications" >/dev/null 2>&1 || true

echo "Installed: $DEST/italian-wars"
echo "Desktop shortcut: $DESKTOP_DIR/the-italian-wars.desktop"
echo "Menu entry: $ENTRY"
