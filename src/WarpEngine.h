#pragma once

#include <QImage>
#include <QPointF>
#include <QSize>

#include <vector>

enum class WarpRegion {
    Face,
    Shoulders,
    Waist,
    Hips,
    Manual
};

enum class WarpMode { Width, Push };

struct WarpOperation {
    WarpMode mode{WarpMode::Width};
    QPointF displacement; // Used by Push strokes; source-image pixel delta.
    WarpRegion region{WarpRegion::Manual};
    QPointF center;          // Pixel coordinates in the source image.
    double horizontalAmount{0.0}; // -1.0 narrows, +1.0 widens.
    double radius{120.0};    // Influence radius in source pixels.
    double feather{0.65};    // Smooth falloff, [0, 1].
    bool enabled{true};
};

class WarpEngine final {
public:
    // Each render starts from the immutable source; operations never compound
    // resampling artifacts across slider updates.
    static QImage render(const QImage& source,
                         const std::vector<WarpOperation>& operations);

private:
    static QPointF inverseMap(const QPointF& destination,
                              const WarpOperation& operation);
};
