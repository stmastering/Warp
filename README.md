# AUTOPORTRAIT WARP — Rust / Windows

Native Rust desktop photo editor. Offline processing; no Python, server, or runtime installation required.

## Features
- Dark desktop interface.
- Open PNG, JPEG, TIFF, BMP, GIF and WebP images.
- Independent width reshaping controls for face, shoulders, waist and hips.
- Click the photo to set each region's center.
- Manual push brush (click and drag).
- Non-destructive preview and full-resolution export.
- Bilinear inverse-mapping renderer; no cloud processing.

**Limitations:** anatomical centers are suggested image-relative starting points, not AI detections. Person segmentation/background protection is not implemented, so nearby background pixels may move too. AI landmarks and segmentation remain future work.

## Download a standalone Windows build
Open the latest successful GitHub Actions run and download the `AutoportraitWarp-Windows-x64` artifact. The ZIP contains `AutoportraitWarp.exe`; it does not require Python or Rust on the target PC.

## Build locally (Windows 10/11 x64)
Install the Rust stable toolchain, then run:
```powershell
cargo test --release
cargo build --release
```
Executable: `target\release\AutoportraitWarp.exe`.

## Architecture
- `src/main.rs`: egui desktop UI, file dialogs, preview and export workflow.
- `src/warp.rs`: native Rust inverse-mapping renderer and bilinear sampling.
- `.github/workflows/build.yml`: Windows tests, release build and ZIP artifact.

Release profile uses size optimization, LTO, one codegen unit and symbol stripping.
