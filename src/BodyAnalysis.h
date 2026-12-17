#pragma once

#include <QPointF>
#include <QRectF>
#include <QSize>

#include <optional>
#include <vector>

class QImage;

enum class BodyPart {
    Face, LeftShoulder, RightShoulder, LeftHip, RightHip, LeftElbow, RightElbow
};

struct BodyLandmark {
    BodyPart part;
    QPointF normalizedPosition;
    float confidence{0.0F};
};

struct DetectedRegion {
    QRectF normalizedBounds;
    QPointF normalizedCenter;
    float confidence{0.0F};
};

struct BodyAnalysis {
    QSize analyzedSize;
    std::vector<BodyLandmark> landmarks;
    std::optional<DetectedRegion> face;
    std::optional<DetectedRegion> shoulders;
    std::optional<DetectedRegion> waist;
    std::optional<DetectedRegion> hips;
    std::vector<float> foregroundMask;
};

class IBodyAnalysisProvider {
public:
    virtual ~IBodyAnalysisProvider() = default;
    virtual BodyAnalysis analyze(const QImage& image) = 0;
    virtual const char* providerName() const noexcept = 0;
};

// Initial lightweight model strategy:
// - Face: compact face detector/landmarker.
// - Body: lightweight pose landmarks + person segmentation.
// - Waist: infer from torso silhouette and pose geometry, not keypoints alone.
// No provider is considered available until runtime and weight licenses have
// been validated for both target platforms.
