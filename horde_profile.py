"""Prepare and launch a dedicated offline Plutonium T6 Wine profile."""
import fcntl
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = Path.home() / "Games/BO2-Horde"
PREFIX = ROOT / "wine"
LOCAL = Path("drive_c/users/player/AppData/Local/Plutonium")
BUILD = "2aff340f22f0c68bf46511c7bbc6167e4bb84524817f54cae08e8f60e6f9afc3"
DESTINATIONS = {"Game menu  /  all maps": None,
                "TranZit": ("zm_transit", "transit"),
                "Buried": ("zm_buried", "processing"),
                "Die Rise": ("zm_highrise", "rooftop"),
                "Mob of the Dead": ("zm_prison", "prison"),
                "Origins": ("zm_tomb", "tomb"),
                "Nuketown": ("zm_nuked", "nuked")}
DEFAULTS = dict(limit=100, wave=100, speed=4, hud=True, dest=0, linked=True, hp=350)
SPEEDS = [0, 500, 250, 150, 80]
POOLS = {64:"horde64.dll", 112:"horde.dll", 224:"horde224.dll", 384:"horde384.dll"}
MAXIMUM = max(POOLS)-4


def pool_for(n):
    return next(size for size in POOLS if n <= size-4)


def selected_pool(cfg):
    return max(POOLS) if cfg.get("full") else pool_for(cfg["limit"])


def valid_preset(data):
    if not isinstance(data, str) or not re.fullmatch(r"[0-9]{1,4}(?:,[0-9]{1,4}){5}",data):
        return False
    limit,hp,delay,wave,pace,hud = map(int,data.split(","))
    return (1 <= limit <= MAXIMUM and hp <= 5000 and delay in SPEEDS
            and wave <= 9999 and pace <= 3 and hud <= 1)


def presets():
    try:
        obj = json.loads((ROOT / "presets.json").read_text())
        if isinstance(obj,dict):
            return {k:v for k,v in obj.items() if k in ("1","2","3") and valid_preset(v)}
    except (ValueError,OSError):
        pass
    return {}


def remember_presets(log):
    saved = presets()
    updated = saved.copy()
    for key,value in re.findall(r"(?m)^\s*\d+:\d+ Horde saved ([123]) ([0-9,]+)\r?$",log):
        if valid_preset(value):
            updated[key] = value
    if updated != saved:
        with tempfile.NamedTemporaryFile(mode="w",dir=ROOT,delete=False) as f:
            json.dump(updated,f,indent=2)
        os.replace(f.name,ROOT/"presets.json")


def previous_session():
    path = ROOT / "last-session.json"
    if path.is_file():
        try:
            data = json.loads(path.read_text())
            if data.get("peak"):
                return f'Last session    /    Reached at least {data["peak"]} live enemies'
        except (OSError, ValueError, KeyError, AttributeError):
            pass
    return "Black Ops II Zombies    •    Solo session"


def size(path):
    return path.stat().st_size if path.exists() else 0


def since(path, offset):
    if not path.exists():
        return ""
    with path.open("rb") as stream:
        if size(path) >= offset:
            stream.seek(offset)
        return stream.read().decode(errors="replace")


def find_local(prefix):
    matches = [path for path in prefix.glob("drive_c/users/*/AppData/Local/Plutonium")
               if (path / "games/t6zm.exe").is_file()]
    if len(matches) != 1:
        raise RuntimeError("Use a dedicated Wine prefix with exactly one Plutonium T6 installation.")
    path = matches[0]
    if path.resolve() != path:
        raise RuntimeError("Plutonium must be inside the Wine prefix, without redirected folders.")
    return path.relative_to(prefix)


def locations(pick=None):
    home = Path.home()
    override = os.getenv("HORDE_PREFIX") or os.getenv("WINEPREFIX")
    choices = [Path(override).expanduser()] if override else [home/"Games/Plutonium/prefix", home/".wine"]
    source = next((p.resolve() for p in choices if (p/"system.reg").is_file()
                   and any(p.glob("drive_c/users/*/AppData/Local/Plutonium/games/t6zm.exe"))), None)
    if not source and pick and not override:
        folder = pick("Select your Plutonium Wine prefix (contains drive_c and system.reg)")
        if folder and (Path(folder) / "system.reg").is_file():
            source = Path(folder).resolve()
    if not source:
        raise RuntimeError("Can't find Plutonium. Set HORDE_PREFIX to the Wine folder containing drive_c.")
    if source == ROOT.resolve() or source in ROOT.resolve().parents or ROOT.resolve() in source.parents:
        raise RuntimeError("Choose a Wine prefix separate from ~/Games/BO2-Horde.")
    steam = "steamapps/common/Call of Duty Black Ops II"
    custom = os.getenv("HORDE_GAME")
    choices = [Path(custom).expanduser()] if custom else [
        source/"drive_c/Black Ops II", home/".local/share/Steam"/steam,
        home/".steam/steam"/steam, source/"drive_c/Program Files (x86)/Steam"/steam]
    game = next((p.resolve() for p in choices if (p/"zone/all/zm_transit.ff").is_file()), None)
    if not game and pick and not custom:
        folder = pick("Select your Black Ops II installation (contains the zone folder)")
        if folder and (Path(folder) / "zone/all/zm_transit.ff").is_file():
            game = Path(folder).resolve()
    if not game:
        raise RuntimeError("Can't find Black Ops II. Set HORDE_GAME to the game folder containing zone/.")
    if game == ROOT.resolve() or game in ROOT.resolve().parents or ROOT.resolve() in game.parents:
        raise RuntimeError("Keep game files separate from ~/Games/BO2-Horde.")
    return source, game


def verify(prefix):
    folder = prefix / LOCAL
    if (json.loads((folder / "info.json").read_text())["revision"] != 5369 or
            hashlib.sha256((folder / "games/t6zm.exe").read_bytes()).hexdigest() != BUILD):
        raise RuntimeError("Unsupported T6 build. Horde requires the verified r5369 profile.")
    if not (folder / "bin/plutonium-bootstrapper-win32.exe").is_file():
        raise RuntimeError("Plutonium bootstrapper is missing.")


def prepare(pick=None):
    global LOCAL
    ROOT.mkdir(parents=True, exist_ok=True, mode=0o700)
    if ROOT.resolve() != ROOT:
        raise RuntimeError("Use a local, non-redirected ~/Games/BO2-Horde folder.")
    if not PREFIX.exists() and not PREFIX.is_symlink():
        source, game = locations(pick)
        LOCAL = find_local(source)
        verify(source)
        skip = ["Black Ops II Modded", "/drive_c/Black Ops II", "/drive_c/HordeGame",
                "crashdumps/", "demos/", "*.log*", "storage/t6/main/", "storage/t6/scripts/",
                "plugins", "Temp/", ".horde-profile", ".update-timestamp"]
        if source in game.parents:
            relative = str(game.relative_to(source))
            if any(c in relative for c in "*?[\\"):
                raise RuntimeError("Choose a game folder without rsync wildcard characters.")
            skip.append("/" + relative)
        print("Preparing a separate offline Wine profile. This can take a few minutes.", flush=True)
        with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
            stage = Path(tmp) / "wine"
            subprocess.run(["rsync", "-a", *["--exclude=" + s for s in skip],
                            str(source)+"/", str(stage)+"/"], check=True)
            if find_local(stage) != LOCAL:
                raise RuntimeError("Could not copy Plutonium.")
            (stage / "drive_c/Black Ops II").symlink_to(game)
            (stage / ".update-timestamp").write_bytes(b"disable\r\n")
            (stage / LOCAL.parent / "Temp").mkdir(exist_ok=True)
            (stage / ".horde-profile").touch()
            verify(stage)
            stage.rename(PREFIX)
    if not (PREFIX / ".horde-profile").is_file() or PREFIX.resolve() != PREFIX:
        raise RuntimeError("Horde needs its own Wine profile. This directory isn't recognized.")
    LOCAL = find_local(PREFIX)
    verify(PREFIX)
    if not (PREFIX / "drive_c/Black Ops II/zone/all/zm_transit.ff").is_file():
        raise RuntimeError("The linked Black Ops II folder is missing. See the installation guide.")
    fast_game(PREFIX)


def fast_game(prefix):
    """Use the existing game data with an empty, profile-local video directory."""
    drive = prefix/"drive_c"
    source = drive/"Black Ops II"
    target = drive/"HordeGame"
    if not target.exists():
        with tempfile.TemporaryDirectory(dir=drive) as tmp:
            stage = Path(tmp)/"game"
            stage.mkdir()
            for item in source.iterdir():
                if item.name.lower() != "video":
                    (stage/item.name).symlink_to(item)
            (stage/"video").mkdir()
            (stage/".horde-game").touch()
            stage.rename(target)
    movies = target/"video"
    if (target.resolve() != target or not (target/".horde-game").is_file()
            or not movies.is_dir() or movies.resolve() != movies
            or not (target/"zone/all/zm_transit.ff").is_file()):
        raise RuntimeError("Check the HordeGame folder in the offline Wine profile.")


def arguments(cfg):
    dest = list(DESTINATIONS.values())[cfg["dest"]]
    if not 1 <= cfg["limit"] <= MAXIMUM or not 0 <= cfg["wave"] <= 9999:
        raise ValueError("Check the horde and round sizes.")
    if not 0 <= cfg["hp"] <= 5000:
        raise ValueError("Check the zombie health setting.")
    values = dict(horde_on=1, horde_limit=cfg["limit"], horde_wave=cfg["wave"],
                  horde_ms=SPEEDS[cfg["speed"]], horde_hud=int(cfg["hud"]), horde_hp=cfg["hp"],
                  horde_pace=0, horde_fast=1, com_introPlayed=1, ui_zm_useloadingmovie=0,
                  tu7_aim_assist_workaround_enabled=1, g_log="horde_play.log", g_logsync=1)
    for key,data in presets().items():
        values["horde_slot"+key] = data
    if dest:
        mode = "zstandard" if dest[0] == "zm_nuked" else "zclassic"
        values.update(g_gametype=mode, ui_gametype=mode, ui_zm_mapstartlocation=dest[1],
                      ui_zm_gamemodegroup="zsurvival" if mode=="zstandard" else "zclassic")
    args = ["/usr/bin/wine", "bin/plutonium-bootstrapper-win32.exe", "t6zm",
            r"C:\HordeGame", "+name", "Horde", "-lan"]
    for key, value in values.items():
        args += ["+set", key, str(value)]
    if dest:
        args += ["+map", dest[0]]
    return args


def stage_mod(cfg, pick=None):
    prepare(pick)
    folder = PREFIX / LOCAL
    plugin = POOLS[selected_pool(cfg)]
    for name, dest in [(plugin, "plugins/horde.dll"), ("horde.gsc", "storage/t6/scripts/zm/horde.gsc")]:
        path = folder / dest
        path.parent.mkdir(parents=True, exist_ok=True)
        if path.resolve() != path:
            raise RuntimeError("The private mod folder contains a redirected path.")
        with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as f:
            f.write((HERE / name).read_bytes())
        os.replace(f.name, path)
    (folder / "storage/t6/main").mkdir(exist_ok=True)


def run(cfg):
    ROOT.mkdir(parents=True, exist_ok=True)
    with (ROOT / "session.lock").open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise RuntimeError("A Horde session is already running.") from None
        args = arguments(cfg)
        stage_mod(cfg)
        if not cfg.get("full"):
            (ROOT / "settings.json").write_text(json.dumps(cfg, indent=2))
        folder = PREFIX / LOCAL
        plugin_log = folder / "plugins/horde.log"
        game_log = folder / "storage/t6/main/horde_play.log"
        start_plugin, start_game = size(plugin_log), size(game_log)
        crashes = set((folder / "crashdumps").glob("*.txt"))
        env = dict(os.environ, WINEPREFIX=str(PREFIX), HORDE_PROFILE="1", WINEDEBUG="-all")
        with (ROOT / "launch.log").open("wb") as log:
            process = subprocess.run(args, env=env, cwd=PREFIX / LOCAL,
                                     stdout=log, stderr=subprocess.STDOUT)
        session_log = since(game_log, start_game)
        remember_presets(session_log)
        matches = re.findall(r"Horde peak (\d+)", session_log)
        summary = dict(peak=max(map(int,matches), default=0), target=cfg["limit"])
        (ROOT / "last-session.json").write_text(json.dumps(summary))
        if set((folder / "crashdumps").glob("*.txt")) - crashes or process.returncode:
            raise RuntimeError(f"The game closed unexpectedly. Try a smaller horde or a slower spawn rate. See {ROOT / 'launch.log'}.")
        if f'Enabled {selected_pool(cfg)} actor slots' not in since(plugin_log, start_plugin):
            raise RuntimeError("Horde could not verify the actor pool. Check the r5369 build and the plugin log.")
