"""Offline launcher checks. No Wine or game launch required."""
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
os.environ["QT_QPA_PLATFORM"] = "offscreen"

from launcher import QApplication, Panel, game


class LauncherTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.app = QApplication([])

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        context = patch.multiple(game, ROOT=root, PREFIX=root / "wine")
        context.start()
        self.addCleanup(context.stop)
        self.panel = Panel()
        self.addCleanup(self.panel.close)

    def test_presets(self):
        self.assertEqual(self.panel.settings(), game.DEFAULTS)
        for button in self.panel.presets:
            button.click()
            self.assertEqual(self.panel.wave.value(), int(button.text()))
            self.assertEqual(self.panel.limit.value(), int(button.text()))
        self.panel.fill.click()
        self.panel.wave.setValue(0)
        self.panel.slider.setValue(100)
        self.assertEqual(self.panel.settings()["wave"], 0)

    def test_pools(self):
        expected = [(1,64), (60,64), (61,112), (108,112),
                    (109,224), (220,224), (221,384), (380,384)]
        for count, capacity in expected:
            self.assertEqual(game.pool_for(count), capacity)
            with patch.object(game, "prepare"):
                game.stage_mod(dict(game.DEFAULTS, limit=count))
            folder = game.PREFIX / game.LOCAL
            self.assertEqual((folder/"plugins/horde.dll").read_bytes(),
                             (game.HERE/game.POOLS[capacity]).read_bytes())
            self.assertEqual((folder/"storage/t6/scripts/zm/horde.gsc").read_bytes(),
                             (game.HERE/"horde.gsc").read_bytes())
        for n in (0,381):
            with self.assertRaises(ValueError):
                game.arguments(dict(game.DEFAULTS,limit=n))

    def test_routes(self):
        for index, destination in enumerate(game.DESTINATIONS.values()):
            args = game.arguments(dict(game.DEFAULTS, dest=index))
            self.assertIn("-lan",args)
            self.assertIn("t6zm",args)
            if destination is None:
                self.assertNotIn("+map",args)
            else:
                self.assertEqual(args[-2:],["+map",destination[0]])

    def test_bad_profile(self):
        game.PREFIX.mkdir()
        with self.assertRaises(RuntimeError):
            game.prepare()
        self.assertFalse((game.PREFIX/game.LOCAL/"plugins/horde.dll").exists())

    def test_custom_wine_user_and_folder_picker(self):
        folder = game.ROOT / "Custom prefix"
        local = Path("drive_c/users/horde fan/AppData/Local/Plutonium")
        (folder/local/"games").mkdir(parents=True)
        (folder/local/"games/t6zm.exe").touch()
        (folder/"system.reg").touch()
        self.assertEqual(game.find_local(folder), local)
        assets = game.ROOT / "Custom game"
        (assets/"zone/all").mkdir(parents=True)
        (assets/"zone/all/zm_transit.ff").touch()
        paths = iter([folder, assets])
        with patch.object(game, "ROOT", game.ROOT / "Horde"), patch.object(Path, "home", return_value=game.ROOT), patch.dict(os.environ, {}, clear=True):
            self.assertEqual(game.locations(lambda _: next(paths)), (folder, assets))
            os.environ.update(HORDE_PREFIX=str(folder), HORDE_GAME=str(assets))
            self.assertEqual(game.locations(), (folder, assets))
            os.environ["HORDE_GAME"] = str(folder)
            with self.assertRaisesRegex(RuntimeError, "HORDE_GAME"):
                game.locations()

    def test_reject_other_game_build(self):
        folder = game.PREFIX/game.LOCAL
        folder.mkdir(parents=True)
        (folder/"info.json").write_text('{"revision":1}')
        with self.assertRaisesRegex(RuntimeError, "r5369"):
            game.verify(game.PREFIX)

    def test_separate_round_setting(self):
        self.panel.fill.click()
        (game.ROOT / "settings.json").write_text(json.dumps(self.panel.settings()))
        restored = Panel()
        self.addCleanup(restored.close)
        restored.limit.setValue(380)
        self.assertEqual(restored.wave.value(),100)
        self.assertFalse(restored.fill.isChecked())

    def test_recover_settings(self):
        (game.ROOT / "settings.json").write_text(json.dumps(dict(
            limit=10**50, wave=-3, linked=False, dest=-1, speed=87, hud="no")))
        restored = Panel()
        self.addCleanup(restored.close)
        self.assertEqual(restored.settings(), dict(limit=380, wave=0, linked=False,
                                                   dest=0, speed=0, hud=True, hp=350))

    def test_health(self):
        for hp in (0, 350, 5000):
            self.panel.hp.setValue(hp)
            args = game.arguments(self.panel.settings())
            self.assertEqual(args[args.index("horde_hp")+1],str(hp))
        for hp in (-1, 5001):
            with self.assertRaises(ValueError):
                game.arguments(dict(game.DEFAULTS,hp=hp))

    def test_direct_play_pool(self):
        cfg = dict(game.DEFAULTS,limit=48,full=True)
        self.assertEqual(game.selected_pool(cfg),384)
        with patch.object(game,"prepare"):
            game.stage_mod(cfg)
        plugin = game.PREFIX/game.LOCAL/"plugins/horde.dll"
        self.assertEqual(plugin.read_bytes(),(game.HERE/"horde384.dll").read_bytes())
        args = game.arguments(cfg)
        self.assertEqual(args[args.index("horde_limit")+1],"48")
        self.assertNotIn("+map",args)
        self.assertIn("-lan",args)

    def test_fast_game(self):
        base = game.PREFIX/"drive_c/Black Ops II"
        (base/"zone/all").mkdir(parents=True)
        (base/"zone/all/zm_transit.ff").touch()
        (base/"video").mkdir()
        clip = base/"video/zm_buried_load.webm"
        clip.write_bytes(b"untouched")
        game.fast_game(game.PREFIX)
        game.fast_game(game.PREFIX)
        folder = game.PREFIX/"drive_c/HordeGame"
        self.assertEqual(list((folder/"video").iterdir()),[])
        self.assertEqual(clip.read_bytes(),b"untouched")
        self.assertEqual((folder/"zone").resolve(),base/"zone")
        args = game.arguments(game.DEFAULTS)
        self.assertEqual(args[3],r"C:\HordeGame")
        self.assertEqual(args[args.index("horde_fast")+1],"1")

    def test_presets_persist(self):
        game.remember_presets("  0:05 Horde saved 2 52,400,80,81,3,0\r\n"
                              "  1:02 Horde saved 1 1,0,0,0,0,1\n")
        game.remember_presets(" 12:59 Horde saved 1 380,5000,250,9999,2,1\n")
        self.assertEqual(game.presets(),{"2":"52,400,80,81,3,0","1":"380,5000,250,9999,2,1"})
        args = game.arguments(game.DEFAULTS)
        self.assertEqual(args[args.index("horde_slot2")+1],"52,400,80,81,3,0")

    def test_invalid_entries(self):
        self.assertFalse(game.valid_preset("380,350,80,100,3,0 +map"))
        self.assertFalse(game.valid_preset("381,350,80,100,3,0"))
        self.assertFalse(game.valid_preset("100,350,80,100,9,0"))
        self.assertFalse(game.valid_preset("100,350,50,100,0,0"))
        game.remember_presets("  0:05 Horde saved 8 52,400,80,81,3,0\n")
        self.assertEqual(game.presets(),{})


if __name__ == "__main__":
    unittest.main()
