# AUTOPORTRAIT WARP — Windows

A local Windows desktop image-warping editor built with Python, PySide6, Pillow and NumPy.

## Current functionality
- Dark desktop interface.
- Open JPEG, PNG, TIFF, BMP and WebP images.
- Local width reshape controls for face, shoulders, waist and hips.
- Independent saved adjustments for each anatomical region.
- Manual push brush (click and drag).
- Non-destructive preview and full-resolution export.
- No cloud processing.

**Important:** automatic AI anatomy detection and background/person segmentation are not implemented yet. Initial region positions are editable starting points, not detections. Manual warp can affect nearby background pixels.

## Build a Windows executable

Recommended: Windows 10/11 x64 and Python 3.11.

1. Install Python 3.11 (enable the Python launcher).
2. Run `build_windows.bat`.
3. The script installs dependencies, runs unit tests and builds the application with PyInstaller.
4. Executable: `dist\AutoportraitWarp\AutoportraitWarp.exe`.

The PyInstaller output is a self-contained application folder; distribute the entire folder, not only the EXE.

## Developer commands

```powershell
py -3.11 -m venv .venv
.venv\Scripts\Activate.ps1
python -m pip install -r requirements-dev.txt
python -m unittest discover -s tests -v
pyinstaller --noconfirm --clean --windowed --name AutoportraitWarp --collect-all PySide6 main.py
```

## Architecture
- `main.py`: PySide6 user interface, image workflow and export.
- `warp_engine.py`: NumPy inverse-mapping renderer with bilinear sampling.
- `tests/`: automated regression tests.
- `.github/workflows/build.yml`: Windows CI, tests, EXE packaging and ZIP artifact.

## Planned
1. Lightweight face landmarks and automatic face-width anchor.
2. Lightweight pose landmarks for shoulder and hip anchors.
3. Torso/person segmentation and background protection.
4. Performance profiling and optimized processing for large images.

Model files will only be bundled after runtime compatibility and redistribution licenses are validated.
