![Horde — Black Ops II Zombies for Plutonium T6. A crowd closes in on Origins.](media/horde.jpg)

<p align="center">
  <strong><a href="https://github.com/OpenNerdz/bo2-horde/releases/latest/download/bo2-horde-linux.zip">Download Horde for Linux ↓</a></strong>
  &nbsp; · &nbsp; <a href="https://github.com/OpenNerdz/bo2-horde/releases/latest">Release notes</a>
  &nbsp; · &nbsp; <a href="https://github.com/OpenNerdz/bo2-horde/issues/new?template=bug.yml">Report a bug</a>
  &nbsp; · &nbsp; <a href="https://github.com/OpenNerdz/bo2-horde/issues/new?template=feedback.yml">Feedback</a>
  &nbsp; · &nbsp; <a href="https://github.com/OpenNerdz/bo2-horde/issues/new?template=request.yml">Request a feature</a>
</p>

# Horde for Black Ops II Zombies

Set a target of **1–380 live zombies** and change it mid-round. Tune their speed and health, save three presets, or skip the intro and drop straight into a map. The **ALIVE** counter tracks living enemies across the map.

**Linux + Wine · Plutonium T6 r5369 · Offline solo only.** The plugin changes the running game's actor capacity. High targets are experimental and can slow down or crash a match. Start with 100.

## Install and play

1. Close Plutonium. [Download the prebuilt ZIP](https://github.com/OpenNerdz/bo2-horde/releases/latest/download/bo2-horde-linux.zip) and extract the whole folder.
2. Open a terminal in **BO2-Horde** and run `bash install.sh`. If prompted, pick your Wine prefix and game folder.
3. Open **BO2 Horde (Offline)** from your applications menu. Pick a map you own and click **Launch offline**.

You need a working Black Ops II Zombies installation, a dedicated Plutonium Wine prefix, system Python 3 with PySide6, Wine, rsync and flock. Setup copies the prefix locally and links the game data. Allow several GB of free space. [Custom paths, updates and removal](START-HERE.md)

> **Want the full range in the first round?** Right-click **BO2 Horde Play** and choose a map. Hold **Aim** and tap **Melee** in game, then raise both **Live target** and **Round minimum**. The first sets how many can be alive together. The second sets how many can arrive over the whole wave.

## In the field

[![Buried with 379 living hostiles and the horde closing in on the player](media/buried.jpg)](media/buried.jpg)

**Buried · 379 alive** &nbsp; The four spare slots and map events can keep the count just below 380. [See measured results](TESTING.md)

| [![Zombies crowding the player in the starting room on Origins](media/origins.jpg)](media/origins.jpg) | [![Horde settings open on Origins with 326 living hostiles](media/menu.jpg)](media/menu.jpg) |
|:---|:---|
| **Origins** · 234 alive | **Live controls** · 326 alive |

Captured in offline test matches with player invulnerability enabled for photography. The Origins images have brightness and contrast adjustments. The downloadable build leaves player damage enabled.

## Control the horde

Hold **right mouse** and tap **V** to open the menu with default bindings. On a controller, hold the left trigger and click the right stick. The match stays live. Taking damage closes the menu.

| Action | Mouse and keyboard | Controller |
|---|---|---|
| Move up / down | Right / left mouse | Left / right trigger |
| Decrease / increase | V / Space | Right stick click / A |
| Save or load a preset | Space | A |
| Close | G | Right bumper |

**Try a longer round.** Set the target to 100, round minimum to 500, health to 350 HP and delay to 150 ms. Replacements arrive as you clear the crowd. Select **Sprint** for more pressure, or **Walk** to keep your distance.

<details>
<summary><strong>Preview the desktop launcher</strong></summary>

<p align="center"><img src="media/launcher.png" width="460" alt="Horde offline launcher with a 100 zombie target, a linked first round and 350 HP"></p>

The desktop panel picks a smaller actor pool for lighter settings. Use **BO2 Horde Play** for access to the full 380 in the in-game menu.

</details>

[Player guide](GUIDE.md) · [Test results](TESTING.md) · [Browse issues](https://github.com/OpenNerdz/bo2-horde/issues)

## Build from source

Install the launcher dependencies above, 32-bit MinGW GCC (`i686-w64-mingw32-gcc`) and `zip`. From a checkout run `bash package.sh` to compile all four plugins, run the launcher tests and produce the release ZIP and SHA-256 checksum. To install your local build, run `bash install.sh`.

Horde is an unofficial fan project. Bring your own game and compatible Plutonium installation. The release excludes game files. Use the regular launcher for public servers and co-op.
