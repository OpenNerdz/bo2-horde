# Horde test notes

## Release check

The prebuilt ZIP was extracted into a clean test home on Linux. The installer discovered a linked Plutonium Wine prefix, created the offline profile and ran again to check upgrades. Both desktop entries passed desktop-file-validate. The installed Play shortcut command launched Buried without a test script, enabled 384 actor slots and started a 100-enemy wave at 350 HP. Aim + Melee opened the menu during the match.

The gallery uses separate capture sessions. The 1920 × 1080 Origins session used an invulnerable player and automatic camera turns to photograph the crowd. The counter and enemies come from the game. The banner uses a crop from that session, color grading and custom lettering.

## Capacity test setup

The tests used the installed Plutonium r5369 build in disposable Wine profiles, LAN mode, and a headless 1280 × 720 Gamescope display. An extra test script kept the player alive, counted living AI on the zombie team, logged the available actor slots and applied damage to the crowd for the clear tests. The installed launcher and ZIP exclude that script.

The measurements represent living hostiles across the map. They do not measure how many enemies are visible from one camera angle, frame rate, multiplayer synchronization or stability over extended play.

## Faster startup

Each direct map launch reached the end of the initial black screen with 384 actor slots. These readings use the game's clock after map initialization. They exclude starting Wine, reading assets and any time in menus. The earlier Buried run with the movie skipped and the original fade reached the same point around seven seconds.

| Direct map | In-game clock at ready |
|---|---:|
| Nuketown | 0.65 s |
| Buried | 0.75 s |
| Mob of the Dead | 0.85 s |
| Origins | 0.85 s |
| Die Rise | 0.95 s |
| TranZit | 0.95 s |

The startup script uses [Plutonium’s function replacement feature](https://plutonium.pw/docs/modding/gsc/new-scripting-features/) for the initial fade and round logic delay. The original map readiness checks remain in place. On Mob of the Dead the player reached the interactive Afterlife sequence. These were startup checks. Quest endings, including the Origins outro, have not been played through.

The regular Buried Solo Play route also reached the ready event at 750 ms without pressing a skip button. The previous run with the movie enabled and manual skip recorded the ready event around 28 seconds. The desktop map actions bypass the lobby countdown, which still occurs when starting a match through the game's own map picker.

## In-game controls and persistence

Tests used the current keyboard and mouse bindings on a virtual game display. In Buried, Aim and Melee opened the menu. Adjusting all six settings changed the target from 50 to 52, the health floor to 400 HP and the delay to 80 ms. The movement checks observed Run, Walk and Sprint in game. All 52 counted enemies reached Sprint. The HUD toggled off and back on. The menu closed with Frag and reopened.

Slot 2 saved in Buried loaded in a fresh TranZit process. Slot 3 saved there was written to the test profile's preset file by the launcher. A separate Play launch went through the title screen and Solo Play into Buried with no test script installed. Slot 3 loaded through the in-game menu before round one. The game logged 384 actor slots and a first wave of 81 with 400 HP.

Both desktop entries passed validation. Thirteen launcher tests cover the direct routes, pool selection, bounds, preset validation and persistence, isolated video directory, isolated installation, path selection, revision checks and desktop controls. Controller bindings were checked in the profile. Physical controller input was not tested.

## Head models and health

The original snapshot loop used a fixed stride and stopped at 32 actors. This caused the game to skip the attachment data that the client uses to draw heads. Before the correction a diagnostic run on Buried showed 103 server-side heads and none in the client table. The corrected run showed 103 on both sides. A separate screen capture showed visible heads and hats with 229 enemies alive.

Controlled upper-torso damage on the earlier build reduced health from 150 to 125 for all 52 sampled enemies, matching a run with the game plugin disabled. The launcher now lets you increase early-round health or return to stock. The [round script](https://github.com/plutoniummod/t6-scripts/blob/main/ZM/Core/maps/mp/zombies/_zm.gsc) computes health before the wave event. The [spawn script](https://github.com/plutoniummod/t6-scripts/blob/main/ZM/Core/maps/mp/zombies/_zm_spawner.gsc) applies that value to fresh spawns.

On Buried the updated plugin reached 379 live enemies with visible faces and hats at stock health. The separate health test used a live target of 380, round minimum of 102 and 350 HP. All 103 sampled live zombies had a head attachment and 350/350 HP before firing. A test script fired game bullets through the crowd. Counting torso hits on full-health targets only, 12 M1911 hits and 16 LSAT hits produced zero one-shot kills. The largest individual torso hits were 25 and 195 damage, respectively. Those results cover the sampled shots and do not guarantee survival against every weapon or hit location.

## Earlier capacity tests before the head fix

Both final runs requested 380 live zombies and set the delay to 80 ms. The test script damaged the living horde at about 110 seconds and cleared replacements at about 125 seconds. The table shows samples taken one second before and after the first clear.

| Map | Round minimum | Highest live count | Before clear | After clear |
|---|---:|---:|---:|---:|
| TranZit | 420 | 377 | 373 | 3 |
| Buried | 380 | 379 | 371 | 1 |

Both matches refilled after the first clear and reached round two after the second. Round two began spawning at about 138 seconds on both maps.

The [sample data](counts.csv) records the live count and available slots every two seconds. The peak column includes readings between samples. Enemies can die or leave play throughout the round. At the peak, both maps had four slots available. On Buried, a fifth slot was already in use before normal spawns began.

An earlier TranZit run reached 380 with a 500-enemy round before the final queue change. Separate launcher checks with a 100 target and a 220 target on TranZit reached 101 and 220 respectively. Map-specific enemies can make the total differ slightly from the target.

## Reproducibility

- The desktop entry passed desktop-file-validate.
- Run `python3 -B test_launcher.py` to check presets, round linking, launch routes, plugin selection, bounds and isolation without launching Wine.
- All four DLLs were rebuilt in a second directory using the included build script and matched the delivered files byte for byte.
- The game loaded the revised largest plugin after checking 379 locations. Only the isolated process changes in memory. The regular Plutonium executable retained the digest below.
- The launcher starts in LAN mode with an explicit offline profile flag. It uses the game's built-in aim tag fallback if a model lacks a requested tag.
- The largest build expands VM object and child variable storage as well as the actor, targeting and entity reference tables. It also increases the local client event queue from 256 to 2,048 entries. A simultaneous clear on Buried exhausted that queue during development. These changes are experimental. Some built-in systems such as lag history still track only the original 32 actors.

## Build reference

The plugin targets the x86 T6 Zombies executable on revision r5369. The native source builds on bo2-maxactors.

- T6 executable SHA-256 `2aff340f22f0c68bf46511c7bbc6167e4bb84524817f54cae08e8f60e6f9afc3`
- Largest plugin SHA-256 `a945dd7f9af51446ae2e364d9844f040334d774b8f1272b0d6ae7b793ffec11d`
