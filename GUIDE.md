# Playing Horde

[Download and install](START-HERE.md) · [Return to the project](README.md)

For the fastest start, **right-click BO2 Horde Play** in the applications menu and choose **Start Buried** or another map. This skips the title screen, map picker and lobby countdown while keeping the full 1–380 target range. If your desktop hides shortcut actions, choose the map in **BO2 Horde (Offline)**.

To use the game’s own map picker, open **BO2 Horde Play** normally. Choose **Online → Solo Play**, pick a map and start a match. The title screen still says Online when this shortcut starts the game in LAN mode. Use Solo Play only. Both Horde shortcuts use the separate Plutonium r5369 Wine profile created during setup.

Both shortcuts use the shared game assets through a separate `C:\HordeGame` folder with an empty video directory. This skips the installed video files, including loading cinematics, without changing Steam’s copies. The script shortens the black screen once players and textures are ready. Maps still need to load their assets. Interactive sequences such as Mob of the Dead’s Afterlife remain playable. The Origins ending has not been tested.

## In-game controls

Hold **Aim** and press **Melee** once, then release both. With default keyboard and mouse bindings, hold the right mouse button and tap **V**. On the default controller layout, hold the left trigger and click the right stick.

| Action | Keyboard and mouse | Controller |
|---|---|---|
| Move up or down | Right or left mouse button | Left or right trigger |
| Decrease or increase | V or Space | Right stick click or A |
| Confirm save or load | Space | A |
| Close | G | Right bumper |

The match keeps running. Open the menu somewhere safe. Taking damage closes it. Hold a button to scroll faster through numbers. The menu uses the game's Aim, Fire, Melee, Jump and Frag actions, so custom bindings follow your game settings.

| Setting | What happens |
|---|---|
| Live target | Changes the spawn limit immediately. Reducing it lets the crowd thin out naturally. Play supports 1–380. |
| Minimum health | Affects fresh spawns. Set 0 for stock health. Existing enemies keep their damage. |
| Spawn delay | Changes the maximum wait between spawns. Choose Stock, 500, 250, 150 or 80 ms. |
| Round minimum | Takes effect on the next ordinary wave. Set 0 for natural wave sizes. |
| Movement | Choose Stock, Walk, Run or Sprint for regular mobile zombies. Crawlers and special AI keep their own rules. |
| Live counter | Shows or hides ALIVE. |

**Presets** store all six settings. Choose slot 1, 2 or 3, move to **Save preset** and press Jump. Press Jump a second time to replace a filled slot. To recall a preset, select its slot and press Jump on **Load preset**. A preset larger than the displayed maximum needs the full Play shortcut.

Presets are available immediately during play. The launcher writes them to `~/Games/BO2-Horde/presets.json` when the game exits. Exit normally and let the launcher finish. Play starts from your last desktop settings with stock movement. Load a preset to restore your custom settings. For larger crowds, also raise the round minimum so the game has enough enemies left to spawn.

## Optional desktop setup

Open **BO2 Horde (Offline)** to configure the first wave before you start or to use a smaller pool. This shortcut still has the in-game menu. The header shows the maximum available until you relaunch.

1. Choose TranZit, Buried, Die Rise, Mob of the Dead, Origins or Nuketown to start directly. Choose **Game menu** for the normal map picker.
2. Pick a live zombie target or type a number. Start with **100**. Try **48** if you want a lighter match.
3. Leave **Match target** on for a large first round. Set **Maximum spawn delay** to **80 ms** for the fastest setting.
4. Leave **Minimum zombie health** at **350 HP** for tougher early waves. Set it to **0** for stock health.
5. Click **Launch offline**. The **ALIVE** counter shows living hostile AI. The game still has to find spawn points and bring enemies into play.

Health applies when the game starts spawning an ordinary wave. Round health keeps increasing once it exceeds this minimum. Damaged zombies stay damaged. Headshots, high-damage weapons and Insta-Kill can still drop an enemy in one hit.

To keep the original round sizes, turn **Match target** off and set **Minimum per round** to **0**. A minimum of 500 and a live target of 100 asks the game to send at least 500 enemies over the round, with replacements arriving as enemies die. Larger natural rounds keep growing. The minimum is applied on the normal wave event. Some special rounds use their own rules.

For a slower start, choose **Stock** for the delay. At **250 ms**, the mod shortens longer intervals to a quarter second. Normal gameplay, available spawn points and the server tick can slow the actual rate.

## Getting the biggest horde

For the largest group, select **TranZit**, **380**, **Match target** and **80 ms**. Let the zombies accumulate. Allow about a minute and a half from map start under the test conditions. To keep a full horde coming after kills, turn off **Match target** and raise **Minimum per round** to a number above 380. You can set it as high as 9,999. That many enemies can take a very long time to clear.

The HUD shows the current count. The launcher shows the highest milestone logged in the last session, so it may display a lower number than you saw in the match. See [test notes](TESTING.md) for the measured counts and limitations.

## What changes

Horde uses real game AI. Play always loads 384 slots. The optional desktop setup selects the smallest compatible pool from this table. Both reserve four slots. Some slots can be busy with deaths, special enemies and map events. Enemies spawned by map scripts can also put the counter slightly above the requested target. High counts can reduce frame rate, exhaust other game resources or crash a match. The highest settings are experimental.

| Live target | Actor slots | Plugin selected |
|---|---:|---|
| 1–60 | 64 | horde64.dll |
| 61–108 | 112 | horde.dll |
| 109–220 | 224 | horde224.dll |
| 221–380 | 384 | horde384.dll |

The plugin changes the running game for this session. It checks the expected game instructions before applying the full set. The launcher verifies the local T6 build and starts it in LAN mode. The game script also checks available slots. If you see **HORDE OFF**, close the game and check the logs.

Use this profile for **offline solo play**. The larger actor index changes the snapshot format. Public servers, co-op, split screen, demo playback, and mixing plugins are outside the tested setup. Use the normal launcher for your ordinary games. The profile has its own settings and progress. The installer skips existing plugins and T6 scripts.

## Troubleshooting

- **Setup cannot find a folder.** Check the [custom location examples](START-HERE.md). The Wine prefix contains `system.reg` and `drive_c`. The Plutonium installation must be inside a single Wine user's local AppData folder.
- **Unsupported build.** The launcher checks the r5369 revision and the exact Zombies executable. Other builds won't launch. Include your revision in a feature request if you need another version.
- **Missing map.** Try TranZit and verify that you own and have installed the selected DLC.
- **Stuttering or crashes.** Use the desktop panel, choose 48 and set the delay to 250 ms. A smaller pool requires a restart.
- **Settings reset.** Close the game and let the launcher finish writing your presets. To clear desktop settings, rename `~/Games/BO2-Horde/settings.json`.
- **Logs.** Check `~/Games/BO2-Horde/launch.log`. Within the Horde Wine copy, look under `drive_c/users/<user>/AppData/Local/Plutonium/` for `plugins/horde.log` and `storage/t6/main/horde_play.log`. Remove paths and personal details before sharing excerpts in a [bug report](https://github.com/OpenNerdz/bo2-horde/issues/new?template=bug.yml).
