#!/usr/bin/python3
"""Horde offline setup panel."""
import json
import sys

from PySide6.QtCore import Qt, QThread, Signal
from PySide6.QtWidgets import (QApplication, QCheckBox, QComboBox, QHBoxLayout,
                               QLabel, QMessageBox, QPushButton, QSlider, QSpinBox,
                               QVBoxLayout, QWidget)

import horde_profile as game


def saved_settings():
    cfg = dict(game.DEFAULTS)
    try:
        saved = json.loads((game.ROOT/"settings.json").read_text())
        for key, value in cfg.items():
            if type(saved.get(key)) is type(value):
                cfg[key] = saved[key]
        if "linked" not in saved:
            cfg["linked"] = cfg["wave"] == cfg["limit"]
    except (OSError, ValueError, AttributeError):
        pass
    cfg["limit"] = max(1, min(cfg["limit"], game.MAXIMUM))
    cfg["wave"] = cfg["limit"] if cfg["linked"] else max(0, min(cfg["wave"], 9999))
    cfg["hp"] = max(0, min(cfg["hp"], 5000))
    if cfg["speed"] not in range(len(game.SPEEDS)):
        cfg["speed"] = 0
    if cfg["dest"] not in range(len(game.DESTINATIONS)):
        cfg["dest"] = 0
    return cfg


class Session(QThread):
    problem = Signal(str)

    def run(self):
        try:
            game.run(self.cfg)
        except Exception as error:
            self.problem.emit(str(error))


class Panel(QWidget):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Horde  •  Black Ops II Zombies")
        self.setFixedWidth(530)
        self.setStyleSheet("""
            QWidget { background:#111419; color:#e6e8ec; font:15px 'DejaVu Sans' }
            QLabel#header { font: bold 42px 'DejaVu Sans'; letter-spacing:3px }
            QLabel#tag { font:bold 12px 'DejaVu Sans'; color:#ffa260; letter-spacing:2px }
            QLabel#sub { color:#b0b8c1; font-size:13px }
            QSpinBox, QComboBox, QPushButton {
                background:#222830; border:1px solid #39424b; border-radius:6px;
                padding:8px; min-height:21px }
            QSpinBox { font-weight:bold; min-width:85px }
            QPushButton:hover, QComboBox:hover, QSpinBox:hover { border-color:#ff9040 }
            QPushButton:checked { border-color:#ff9040; color:#ffad71; background:#38251f }
            QPushButton#start { background:#ff9248; color:#19120b; padding:13px; font-weight:bold }
            QPushButton#start:hover { background:#ffad75 }
            QPushButton#start:disabled { background:#464b52; color:white }
            QSlider::groove:horizontal { background:#343b45; height:5px; border-radius:2px }
            QSlider::sub-page:horizontal { background:#ff9248; border-radius:2px }
            QSlider::handle:horizontal { background:#ffdaba; width:16px; margin:-6px 0; border-radius:8px }
            QCheckBox { spacing:9px; padding:3px 0 }
        """)
        col = QVBoxLayout(self)
        col.setContentsMargins(30, 25, 30, 25)
        col.setSpacing(12)
        def label(text, kind="", layout=col):
            elem = QLabel(text)
            elem.setObjectName(kind)
            layout.addWidget(elem)
            return elem

        row = QHBoxLayout()
        col.addLayout(row)
        label("HORDE", "header", row)
        row.addStretch()
        label("T6   /   OFFLINE", "tag", row)
        self.summary = label(game.previous_session(), "sub")
        col.addSpacing(5)
        self.dest = QComboBox()
        self.dest.addItems(list(game.DESTINATIONS))
        self.dest.setAccessibleName("Start location")
        col.addWidget(self.dest)

        row = QHBoxLayout()
        col.addLayout(row)
        label("Live zombie target", "", row)
        row.addStretch()
        self.limit = QSpinBox()
        self.limit.setRange(1, game.MAXIMUM)
        self.limit.setAccessibleName("Live target")
        row.addWidget(self.limit)
        self.slider = QSlider(Qt.Orientation.Horizontal)
        self.slider.setRange(1,game.MAXIMUM)
        self.slider.setAccessibleName("Live target")
        self.slider.valueChanged.connect(self.limit.setValue)
        self.limit.valueChanged.connect(self.slider.setValue)
        col.addWidget(self.slider)
        row = QHBoxLayout()
        col.addLayout(row)
        self.presets = []
        for count in (48, 100, 150, 220, 300, game.MAXIMUM):
            btn = QPushButton(str(count))
            btn.setCheckable(True)
            btn.clicked.connect(lambda _, n=count: self.preset(n))
            row.addWidget(btn)
            self.presets.append(btn)
        self.note = label("", "sub")
        self.note.setWordWrap(True)
        self.note.setMinimumHeight(39)

        self.wave = QSpinBox()
        self.wave.setRange(0, 9999)
        self.wave.setSpecialValueText("Stock")
        self.wave.setAccessibleName("Minimum per round")
        row = QHBoxLayout()
        col.addLayout(row)
        label("Minimum per round", "", row)
        row.addStretch()
        row.addWidget(self.wave)
        self.fill = QPushButton("Match target")
        self.fill.setCheckable(True)
        self.fill.setToolTip("Keep the minimum round size equal to the live target.")
        self.fill.toggled.connect(self.match)
        row.addWidget(self.fill)
        label("Turn off Match target and set 0 for stock round sizes.", "sub")

        self.hp = QSpinBox()
        self.hp.setRange(0, 5000)
        self.hp.setSingleStep(50)
        self.hp.setSpecialValueText("Stock")
        self.hp.setSuffix(" HP")
        self.hp.setAccessibleName("Minimum zombie health")
        self.hp.setToolTip("Set 0 for normal health. Later rounds can exceed this minimum.")
        row = QHBoxLayout()
        col.addLayout(row)
        label("Minimum zombie health", "", row)
        row.addStretch()
        row.addWidget(self.hp)

        self.speed = QComboBox()
        self.speed.addItems(["Stock", "500 ms", "250 ms", "150 ms", "80 ms"])
        self.speed.setAccessibleName("Maximum spawn delay")
        row = QHBoxLayout()
        col.addLayout(row)
        label("Maximum spawn delay", "", row)
        row.addStretch()
        row.addWidget(self.speed)
        self.hud = QCheckBox("Show live count in game")
        col.addWidget(self.hud)
        col.addSpacing(3)
        self.start = QPushButton("Launch offline")
        self.start.setObjectName("start")
        self.start.clicked.connect(self.launch)
        col.addWidget(self.start)
        label("In game, hold Aim and press Melee to open Horde.", "sub")
        self.session = Session(self)
        self.session.problem.connect(lambda msg: QMessageBox.warning(self, "Horde", msg))
        self.session.finished.connect(self.ready)
        self.limit.valueChanged.connect(self.refresh)

        cfg = saved_settings()
        self.dest.setCurrentIndex(cfg["dest"])
        self.limit.setValue(cfg["limit"])
        self.wave.setValue(cfg["wave"])
        self.hp.setValue(cfg["hp"])
        self.fill.setChecked(cfg["linked"])
        self.speed.setCurrentIndex(cfg["speed"])
        self.hud.setChecked(cfg["hud"])
        self.refresh()

    def preset(self, n):
        self.limit.setValue(n)
        self.refresh()

    def match(self, linked):
        self.wave.setReadOnly(linked)
        if linked:
            self.wave.setValue(self.limit.value())

    def refresh(self):
        n = self.limit.value()
        if self.fill.isChecked():
            self.wave.setValue(n)
        for b in self.presets:
            b.setChecked(int(b.text())==n)
        pool = game.pool_for(n)
        note = ("Recommended for regular play. Map events and special enemies can reduce the live count." if n<=60
                else "Experimental. Large groups can cause slowdowns or crashes. Try 48 if unstable.")
        self.note.setText(f"In-game limit {pool-4}   /   {note}")

    def settings(self):
        return dict(limit=self.limit.value(), wave=self.wave.value(),
                    dest=self.dest.currentIndex(), speed=self.speed.currentIndex(),
                    hud=self.hud.isChecked(), linked=self.fill.isChecked(), hp=self.hp.value())

    def launch(self):
        self.session.cfg = self.settings()
        self.setEnabled(False)
        self.start.setText("Offline session running…")
        self.session.start()

    def ready(self):
        self.setEnabled(True)
        self.start.setText("Launch offline")
        self.summary.setText(game.previous_session())
        self.showNormal()

    def closeEvent(self, event):
        if self.session.isRunning():
            event.ignore()
            self.showMinimized()
        else:
            super().closeEvent(event)


if __name__ == "__main__":
    if "--play" in sys.argv:
        # Use the last desktop values, keeping the saved route untouched.
        try:
            dest = 0
            if "--map" in sys.argv:
                selected = sys.argv[sys.argv.index("--map")+1]
                dest = list(game.DESTINATIONS).index(selected)
            game.run(dict(saved_settings(), full=True, dest=dest))
        except Exception as error:
            app = QApplication(sys.argv)
            QMessageBox.warning(None, "BO2 Horde Play", str(error))
            sys.exit(1)
    else:
        app = QApplication(sys.argv)
        app.setStyle("Fusion")
        panel = Panel()
        panel.show()
        sys.exit(app.exec())
