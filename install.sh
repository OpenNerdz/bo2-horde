#!/bin/bash
# User-local installer for the prebuilt Linux release.
set -euo pipefail
cd -- "$(dirname -- "$0")"
umask 077
fail() { printf 'Horde setup stopped. %s\n' "$*" >&2; exit 1; }
[[ $EUID != 0 ]] || fail "Run as your own user without sudo."
for tool in /usr/bin/python3 /usr/bin/wine rsync flock install; do
    command -v "$tool" >/dev/null || fail "Install $tool and try again."
done
/usr/bin/python3 -B -c 'import PySide6.QtWidgets' 2>/dev/null || fail "Install PySide6 (QtWidgets) for /usr/bin/python3. See the setup guide."
plugins=(horde64.dll horde.dll horde224.dll horde384.dll)
for file in "${plugins[@]}" horde.gsc horde_profile.py launcher.py horde.svg; do
    [[ -s $file ]] || fail "Missing $file. Extract bo2-horde-linux.zip from Releases or run bash build.sh in the source tree."
done
app="$HOME/Games/BO2-Horde/app"
entry="$HOME/.local/share/applications/opennerdz-horde-offline.desktop"
play="$HOME/.local/share/applications/opennerdz-horde-play.desktop"
mkdir -p "$HOME/Games/BO2-Horde"
[[ ! -L $app && ! -L $HOME/Games/BO2-Horde ]] || fail 'Use an unlinked install folder.'
exec 9>>"$HOME/Games/BO2-Horde/session.lock"
flock -n 9 || { echo "Exit the Horde game before installing." >&2; exit 1; }

for shortcut in "$entry" "$play"; do
    if [[ -e "$shortcut" ]] && ! grep -qF 'X-Horde-Launcher=true' "$shortcut"; then
        echo "An unrelated desktop entry already uses $shortcut" >&2
        exit 1
    fi
done
/usr/bin/python3 -B - <<'PY'
import horde_profile as h
import os
import subprocess
from PySide6.QtWidgets import QApplication, QFileDialog

def choose(title):
    if not (os.getenv("DISPLAY") or os.getenv("WAYLAND_DISPLAY")):
        return ""
    app = QApplication.instance() or QApplication([])
    return QFileDialog.getExistingDirectory(None, title, str(h.Path.home()))

try:
    h.stage_mod(h.DEFAULTS, choose)
except (RuntimeError, OSError, ValueError, KeyError, subprocess.CalledProcessError) as e:
    raise SystemExit(f"Horde setup stopped. {e}")
PY
mkdir -p "$app" "$(dirname "$entry")"
install -m 644 horde_profile.py horde.gsc horde.svg "${plugins[@]}" "$app/"
install -m 755 launcher.py "$app/"

cat >"$entry" <<EOF
[Desktop Entry]
Type=Application
Name=BO2 Horde (Offline)
Comment=Set the zombie count for an offline Black Ops II match
Exec=/usr/bin/python3 -B "$app/launcher.py"
Path=$app
Icon=$app/horde.svg
Categories=Game;ActionGame;
Terminal=false
X-Horde-Launcher=true
EOF
cat >"$play" <<EOF
[Desktop Entry]
Type=Application
Name=BO2 Horde Play
Comment=Offline solo with the full in-game Horde menu. Hold Aim and press Melee in a match.
Exec=/usr/bin/python3 -B "$app/launcher.py" --play
Path=$app
Icon=$app/horde.svg
Categories=Game;ActionGame;
Terminal=false
X-Horde-Launcher=true
Actions=Buried;TranZit;DieRise;Mob;Origins;Nuketown;
EOF
for route in 'Buried:Buried' 'TranZit:TranZit' 'DieRise:Die Rise' 'Mob:Mob of the Dead' 'Origins:Origins' 'Nuketown:Nuketown'; do
    cat >>"$play" <<EOF

[Desktop Action ${route%%:*}]
Name=Start ${route#*:}
Exec=/usr/bin/python3 -B "$app/launcher.py" --play --map "${route#*:}"
EOF
done
chmod +x "$entry" "$play"
echo "BO2 Horde Play and BO2 Horde (Offline) are installed. Open BO2 Horde (Offline) to pick your first map."
