from __future__ import annotations

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageOps
from PySide6.QtCore import Qt, QPointF
from PySide6.QtGui import QImage, QPixmap, QPainter, QPen, QColor
from PySide6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QLabel, QPushButton, QComboBox,
    QSlider, QVBoxLayout, QHBoxLayout, QFileDialog, QMessageBox, QFrame
)

from warp_engine import WarpOperation, render_warp


def pil_to_qimage(image: Image.Image) -> QImage:
    rgba = image.convert("RGBA")
    data = rgba.tobytes("raw", "RGBA")
    return QImage(data, rgba.width, rgba.height, rgba.width * 4,
                  QImage.Format.Format_RGBA8888).copy()


class Canvas(QLabel):
    def __init__(self):
        super().__init__()
        self.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.setMinimumSize(500, 400)
        self.setStyleSheet("background:#101216;border:0;")
        self.source_size = (0, 0)
        self.anchor = None
        self.drag_start = None
        self.on_anchor = None
        self.on_stroke = None
        self._pixmap = None

    def show_image(self, image: Image.Image):
        self._pixmap = QPixmap.fromImage(pil_to_qimage(image))
        self._refresh()

    def _refresh(self):
        if self._pixmap:
            self.setPixmap(self._pixmap.scaled(
                self.size(), Qt.AspectRatioMode.KeepAspectRatio,
                Qt.TransformationMode.SmoothTransformation))

    def resizeEvent(self, event):
        super().resizeEvent(event)
        self._refresh()

    def _image_point(self, pos):
        if not self._pixmap or self.source_size[0] == 0:
            return None
        shown = self.pixmap()
        ox = (self.width() - shown.width()) / 2
        oy = (self.height() - shown.height()) / 2
        x, y = pos.x() - ox, pos.y() - oy
        if x < 0 or y < 0 or x >= shown.width() or y >= shown.height():
            return None
        return (x * self.source_size[0] / shown.width(),
                y * self.source_size[1] / shown.height())

    def mousePressEvent(self, event):
        if event.button() == Qt.MouseButton.LeftButton:
            p = self._image_point(event.position().toPoint())
            if p:
                self.anchor = p
                self.drag_start = p
                if self.on_anchor:
                    self.on_anchor(p)
        super().mousePressEvent(event)

    def mouseReleaseEvent(self, event):
        if event.button() == Qt.MouseButton.LeftButton and self.drag_start:
            end = self._image_point(event.position().toPoint())
            if end and self.on_stroke:
                self.on_stroke(self.drag_start, end)
            self.drag_start = None
        super().mouseReleaseEvent(event)


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("AUTOPORTRAIT  /  WARP")
        self.resize(1280, 820)
        self.source = None
        self.preview = None
        self.operations: list[WarpOperation] = []
        self.region_ops: dict[str, WarpOperation] = {}
        self.anchor = None
        self.active = "Face"
        self.canvas = Canvas()
        self.canvas.on_anchor = self.set_anchor
        self.canvas.on_stroke = self.add_stroke
        self._build_ui()
        self._theme()

    def _build_ui(self):
        root = QWidget()
        row = QHBoxLayout(root)
        row.setContentsMargins(0, 0, 0, 0)
        row.setSpacing(0)
        side = QFrame()
        side.setObjectName("sidebar")
        side.setFixedWidth(310)
        controls = QVBoxLayout(side)
        controls.setContentsMargins(22, 24, 22, 22)
        controls.setSpacing(14)

        brand = QLabel("AUTOPORTRAIT")
        brand.setObjectName("brand")
        controls.addWidget(brand)
        sub = QLabel("W A R P   /   STUDIO")
        sub.setObjectName("muted")
        controls.addWidget(sub)

        open_btn = QPushButton("＋   Open image")
        open_btn.setObjectName("primary")
        open_btn.clicked.connect(self.open_image)
        controls.addWidget(open_btn)

        section = QLabel("TRANSFORM")
        section.setObjectName("section")
        controls.addWidget(section)
        controls.addWidget(QLabel("Anatomical area"))
        self.region = QComboBox()
        self.region.addItems(["Face", "Shoulders", "Waist", "Hips", "Manual push brush"])
        self.region.currentTextChanged.connect(self.select_region)
        controls.addWidget(self.region)

        hint = QLabel("Click the center of the target area. In Manual mode, drag across the image to push pixels.")
        hint.setWordWrap(True)
        hint.setObjectName("muted")
        controls.addWidget(hint)

        self.strength_label = QLabel("Width  ·  0%")
        controls.addWidget(self.strength_label)
        self.strength = QSlider(Qt.Orientation.Horizontal)
        self.strength.setRange(-65, 65)
        self.strength.valueChanged.connect(self.update_preview)
        self.strength.valueChanged.connect(lambda v: self.strength_label.setText(f"Width  ·  {v:+d}%"))
        controls.addWidget(self.strength)

        self.radius_label = QLabel("Influence radius  ·  220 px")
        controls.addWidget(self.radius_label)
        self.radius = QSlider(Qt.Orientation.Horizontal)
        self.radius.setRange(40, 900)
        self.radius.setValue(220)
        self.radius.valueChanged.connect(self.update_preview)
        self.radius.valueChanged.connect(lambda v: self.radius_label.setText(f"Influence radius  ·  {v} px"))
        controls.addWidget(self.radius)

        workflow = QLabel("WORKFLOW")
        workflow.setObjectName("section")
        controls.addWidget(workflow)
        info = QLabel("Non-destructive editing\nPreview is rendered from the original image. Export keeps full resolution.")
        info.setWordWrap(True)
        info.setObjectName("muted")
        controls.addWidget(info)
        controls.addStretch()

        reset = QPushButton("Reset all")
        reset.clicked.connect(self.reset_edits)
        controls.addWidget(reset)
        export = QPushButton("Export result")
        export.setObjectName("primary")
        export.clicked.connect(self.export_image)
        controls.addWidget(export)

        workspace = QWidget()
        work = QVBoxLayout(workspace)
        work.setContentsMargins(0, 0, 0, 0)
        top = QHBoxLayout()
        title = QLabel("Body & face reshape")
        title.setObjectName("title")
        top.addWidget(title)
        top.addStretch()
        self.status = QLabel("No image loaded")
        self.status.setObjectName("muted")
        top.addWidget(self.status)
        top_frame = QFrame()
        top_frame.setObjectName("topbar")
        top_frame.setLayout(top)
        work.addWidget(top_frame)
        work.addWidget(self.canvas, 1)
        row.addWidget(side)
        row.addWidget(workspace, 1)
        self.setCentralWidget(root)

    def _theme(self):
        self.setStyleSheet("""
            QMainWindow,QWidget {background:#171a20;color:#e7eaf0;font-family:'Segoe UI';font-size:13px}
            #sidebar {background:#1d2129;border-right:1px solid #2a303a}
            #brand {font-size:19px;font-weight:800;letter-spacing:1px}
            #muted {color:#8d97a6}
            #section {color:#6fd8c4;font-size:10px;font-weight:800;letter-spacing:2px}
            #title {font-size:15px;font-weight:650}
            #topbar {background:#1d2129;border-bottom:1px solid #2a303a;padding:16px}
            QComboBox,QPushButton {background:#292f39;border:1px solid #394250;border-radius:7px;padding:10px}
            QPushButton#primary {background:#287d70;color:white;font-weight:700}
            QPushButton:hover {background:#35404b}
            QSlider::groove:horizontal {height:5px;background:#39414d;border-radius:2px}
            QSlider::sub-page:horizontal {background:#55cbb5}
            QSlider::handle:horizontal {background:#e8f4f1;width:15px;margin:-6px 0;border-radius:7px}
        """)

    def open_image(self):
        path, _ = QFileDialog.getOpenFileName(self, "Open image", "",
            "Images (*.png *.jpg *.jpeg *.tif *.tiff *.bmp *.webp)")
        if not path:
            return
        try:
            self.source = ImageOps.exif_transpose(Image.open(path)).convert("RGB")
            self.operations.clear()
            self.region_ops.clear()
            self.anchor = self._suggested_anchor(self.active)
            self.status.setText(f"{self.source.width} × {self.source.height}")
            self.update_preview()
        except Exception as exc:
            QMessageBox.warning(self, "Open image", str(exc))

    def _suggested_anchor(self, region):
        if self.source is None:
            return None
        y = {"Face": .22, "Shoulders": .38, "Waist": .58, "Hips": .70}.get(region, .5)
        return (self.source.width * .5, self.source.height * y)

    def select_region(self, text):
        self.active = "Manual" if text.startswith("Manual") else text
        self.anchor = None if self.active == "Manual" else self._suggested_anchor(self.active)
        if self.active != "Manual":
            saved = self.region_ops.get(self.active)
            if saved:
                self.anchor = saved.center
            self.strength.blockSignals(True)
            self.radius.blockSignals(True)
            self.strength.setValue(round(-(saved.strength * 100)) if saved else 0)
            self.radius.setValue(round(saved.radius) if saved else 220)
            self.strength.blockSignals(False)
            self.radius.blockSignals(False)
            self.strength_label.setText(f"Width  ·  {self.strength.value():+d}%")
            self.radius_label.setText(f"Influence radius  ·  {self.radius.value()} px")
        self.update_preview()

    def set_anchor(self, point):
        self.anchor = point
        self.update_preview()

    def add_stroke(self, start, end):
        if self.source is None or self.active != "Manual":
            return
        self.operations.append(WarpOperation("push", start, end, self.radius.value()))
        self.update_preview()

    def update_preview(self, *_):
        if self.source is None:
            return
        scale = min(1.0, 1800 / max(self.source.size))
        if scale < 1:
            size = (round(self.source.width * scale), round(self.source.height * scale))
            self.preview = self.source.resize(size, Image.Resampling.LANCZOS)
        else:
            self.preview = self.source
        sx, sy = self.preview.width / self.source.width, self.preview.height / self.source.height
        if self.active != "Manual" and self.anchor:
            self.region_ops[self.active] = WarpOperation(
                "width", self.anchor, (0, 0), self.radius.value(),
                -self.strength.value() / 100, self.active)
        all_ops = list(self.operations) + list(self.region_ops.values())
        ops = [WarpOperation(
            o.mode, (o.center[0] * sx, o.center[1] * sy),
            (o.displacement[0] * sx, o.displacement[1] * sy),
            o.radius * (sx + sy) / 2, o.strength, o.region
        ) for o in all_ops]
        result = render_warp(self.preview, ops)
        self.canvas.source_size = result.size
        self.canvas.show_image(result)

    def export_image(self):
        if self.source is None:
            return
        path, selected = QFileDialog.getSaveFileName(self, "Export image",
            "autoportrait-warp.png", "PNG (*.png);;JPEG (*.jpg *.jpeg);;TIFF (*.tif *.tiff)")
        if not path:
            return
        sx, sy = self.source.width / self.preview.width, self.source.height / self.preview.height
        if self.active != "Manual" and self.anchor:
            self.region_ops[self.active] = WarpOperation(
                "width", self.anchor, (0, 0), self.radius.value(),
                -self.strength.value() / 100, self.active)
        all_ops = list(self.operations) + list(self.region_ops.values())
        ops = [WarpOperation(
            o.mode, (o.center[0] * sx, o.center[1] * sy),
            (o.displacement[0] * sx, o.displacement[1] * sy),
            o.radius * (sx + sy) / 2, o.strength, o.region
        ) for o in all_ops]
        try:
            render_warp(self.source, ops).save(path)
            self.status.setText("Exported  " + Path(path).name)
        except Exception as exc:
            QMessageBox.warning(self, "Export image", str(exc))

    def reset_edits(self):
        self.operations.clear()
        self.region_ops.clear()
        self.strength.setValue(0)
        self.anchor = self._suggested_anchor(self.active)
        self.update_preview()


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Autoportrait Warp")
    window = MainWindow()
    window.show()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
