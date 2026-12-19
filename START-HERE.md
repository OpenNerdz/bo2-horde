# BO2 Horde · Quick start

**Linux • Wine • Plutonium T6 Zombies r5369 • Offline solo only**

1. Close the game and Plutonium. Use your own working Black Ops II installation and a dedicated Plutonium Wine prefix. Setup copies this prefix locally, so allow several GB of free space.
2. Extract the full ZIP. In the folder with `install.sh`, right-click and open a terminal. Run `bash install.sh` as your own user. No sudo or compiler required.
3. Open **BO2 Horde (Offline)** in your applications menu. Pick a map you own, leave the target at **100** and click **Launch offline**. Try **48** if the game stutters.

Setup needs Wine at `/usr/bin/wine`, system Python 3 with PySide6 QtWidgets, rsync, Bash and flock. On a desktop it asks for missing folders. Pick the Wine folder containing `drive_c`, then the game folder containing `zone`. A different game revision will stop setup.

For custom paths, set one or both options on first install.

```bash
HORDE_PREFIX="/path/to/prefix" HORDE_GAME="/path/to/Black Ops II" bash install.sh
```

## In a match

Hold **Aim** and tap **Melee** to open Horde. Use Aim and Fire to scroll, Melee and Jump to change values, and Frag to close. The game keeps running. Your bindings may differ. The desktop shortcut **BO2 Horde Play** always enables the full range of 1–380. Right-click it to jump straight into a map.

Large crowds can cause crashes. The live target is a ceiling for regular spawns. The round minimum sets how many will arrive over the wave. For a longer fight, set the round minimum higher than the live target. Set minimum health to 0 for stock damage progression.

## Maintenance

Re-run the installer with the game closed to update. It reuses the local profile. If you move the game, move the old Horde folder aside and install again. To uninstall, close the game, preserve any wanted settings and progress, then move `~/Games/BO2-Horde` and both `opennerdz-horde-*.desktop` files in `~/.local/share/applications` to Trash. Leave the original game and Wine prefix in place.

[Full guide](https://github.com/OpenNerdz/bo2-horde#readme) · [Bugs, feedback and requests](https://github.com/OpenNerdz/bo2-horde/issues/new/choose)
