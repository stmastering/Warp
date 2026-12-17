# WARP architecture and model selection

## Product boundary

WARP is a local, non-generative geometry editor. AI inference proposes anatomy and masks; it does not synthesize or repaint pixels. The render path samples the original image through an inverse displacement field.

## Current milestone

The current application contains:
- Qt 6 dark desktop shell;
- local image open/export;
- face, shoulder, waist and hip region controls;
- click-to-place region anchors;
- non-destructive CPU inverse-mapped local width warp;
- preview from a downscaled source and full-resolution export.

Region anchor defaults are only UI conveniences. They are not automatic detections. Automatic anatomy is a separate milestone behind IBodyAnalysisProvider.

## Lightweight model strategy

Keep model/runtime dependencies optional and behind IBodyAnalysisProvider.

1. Face width: evaluate OpenCV Zoo YuNet for face bounding-box initialization (small ONNX weight) and a compact landmark model if cheek/jaw contour accuracy is needed.
2. Shoulders and hips: MediaPipe Pose Landmarker Lite is the initial candidate because its task bundle is small and provides body landmarks. Validate native C++ integration and redistribution terms before bundling.
3. Waist and hip contour: use a person/torso segmentation mask plus pose landmarks. Keypoints alone cannot determine a waist contour reliably.
4. Fallback: manual anchor placement always remains available when inference is uncertain, the person is occluded, or multiple people are present.

Do not ship Sapiens or large human-parsing networks in the first version. Do not silently download model weights at runtime. Model downloads should be explicit, versioned, checksummed, and accompanied by their license notices.

## Rendering

- Operations are stored in source-image coordinates.
- Preview may be downscaled; operation centers and radii are scaled for preview.
- Export rescales operations and renders from the immutable full-resolution source.
- UI width slider uses negative values to narrow and positive values to widen.
- Future background protection should use a foreground confidence mask, locked user strokes and boundary constraints. A simple person mask alone is insufficient around hair, hands and occlusions.

## Next implementation milestones

- Add inference provider and model asset manager.
- Integrate face geometry first (face width is the highest-priority automatic control).
- Integrate pose landmarks for shoulder and hip anchors.
- Derive waist from torso silhouette and pose-normalized coordinates.
- Add a manual freeze/restore mask and GPU backend after profiling the CPU reference renderer.
