# AUTOPORTRAIT WARP

Cross-platform desktop application for non-destructive portrait/body reshaping.

## Current implementation

- Qt 6 / C++20 desktop shell with a dark editing interface.
- CPU inverse-mapping warp engine (source image remains immutable).
- Localized width controls for face, shoulders, waist and hips.
- Manual placement of each region by clicking the preview.
- Manual push brush by click-dragging in Manual push brush mode.
- Strength and influence-radius controls, reset and export.
- No cloud processing and no generative image reconstruction.

> The first milestone is a working geometric editor. Automatic anatomical placement is an adapter point, not yet an implemented AI feature. Do not treat preset anchor positions as AI detection.

## Build

Requirements: CMake 3.21+, C++20 compiler, Qt 6 Widgets.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/<platform>
cmake --build build --config Release
```

On macOS, use the Qt installation for the active architecture. On Windows, configure with the matching MSVC toolchain and Qt kit.

## Controls

1. Open an image.
2. Select Face / Shoulders / Waist / Hips.
3. Click the center of the target region in the preview to place its anchor.
4. Adjust Width and Radius.
5. Export the result.

The operation is non-destructive: every preview is rendered from the original image and the current operation list, avoiding cumulative resampling.

## Architecture

- `WarpEngine`: deterministic inverse displacement renderer.
- `ImageCanvas`: image display and region-anchor placement.
- `MainWindow`: dark UI, operation controls and export.
- `BodyAnalysisProvider` (planned): pluggable landmark/segmentation inference boundary.

## AI integration roadmap

The initial AI candidate is MediaPipe Face Landmarker for face geometry and MediaPipe Pose Landmarker Lite for shoulders/hips/torso landmarks and person masks. Model files and runtime integration will be added behind a provider interface after validating native C++ packaging, model licensing and inference support on both platforms. Waist placement will combine pose landmarks with a person/torso contour; pose keypoints alone do not identify a waist boundary precisely.

## License

Project license and model-weight licenses must be reviewed before distribution. Non-commercial intent does not automatically override third-party model or dataset terms.
