#include "WarpEngine.h"

#include <QColor>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace {
double smoothFalloff(double distance, double radius, double feather)
{
    if (radius <= 0.0 || distance >= radius)
        return 0.0;

    const double t = std::clamp(distance / radius, 0.0, 1.0);
    const double edge = std::clamp(feather, 0.0, 1.0);
    const double inner = 1.0 - edge;
    if (t <= inner)
        return 1.0;

    const double u = (t - inner) / std::max(edge, 1e-6);
    // Smoothstep from full influence to zero at the outer radius.
    return 1.0 - (u * u * (3.0 - 2.0 * u));
}

QRgb sampleBilinear(const QImage& image, double x, double y)
{
    x = std::clamp(x, 0.0, static_cast<double>(image.width() - 1));
    y = std::clamp(y, 0.0, static_cast<double>(image.height() - 1));

    const int x0 = static_cast<int>(std::floor(x));
    const int y0 = static_cast<int>(std::floor(y));
    const int x1 = std::min(x0 + 1, image.width() - 1);
    const int y1 = std::min(y0 + 1, image.height() - 1);
    const double fx = x - x0;
    const double fy = y - y0;

    const QColor c00 = QColor::fromRgba(image.pixel(x0, y0));
    const QColor c10 = QColor::fromRgba(image.pixel(x1, y0));
    const QColor c01 = QColor::fromRgba(image.pixel(x0, y1));
    const QColor c11 = QColor::fromRgba(image.pixel(x1, y1));

    const auto mix = [fx, fy](int a, int b, int c, int d) {
        const double top = a * (1.0 - fx) + b * fx;
        const double bottom = c * (1.0 - fx) + d * fx;
        return qBound(0, qRound(top * (1.0 - fy) + bottom * fy), 255);
    };

    return qRgba(
        mix(c00.red(), c10.red(), c01.red(), c11.red()),
        mix(c00.green(), c10.green(), c01.green(), c11.green()),
        mix(c00.blue(), c10.blue(), c01.blue(), c11.blue()),
        mix(c00.alpha(), c10.alpha(), c01.alpha(), c11.alpha()));
}
} // namespace

QPointF WarpEngine::inverseMap(const QPointF& destination,
                               const WarpOperation& operation)
{
    const double dx = destination.x() - operation.center.x();
    const double dy = destination.y() - operation.center.y();
    const double distance = std::hypot(dx, dy);
    const double influence = smoothFalloff(distance, operation.radius, operation.feather);

    if (operation.mode == WarpMode::Push) {
        return {destination.x() - operation.displacement.x() * influence,
                destination.y() - operation.displacement.y() * influence};
    }

    // The UI negates the intuitive width slider so positive UI values widen.
    // Vertical influence is deliberately softer to avoid a pinched look.
    const double strength = std::clamp(operation.horizontalAmount, -0.75, 0.75);
    const double scale = 1.0 + strength * influence;
    const double sourceX = operation.center.x() + dx * scale;
    const double verticalScale = 1.0 + (scale - 1.0) * 0.16;
    const double sourceY = operation.center.y() + dy * verticalScale;
    return {sourceX, sourceY};
}

QImage WarpEngine::render(const QImage& input,
                          const std::vector<WarpOperation>& operations)
{
    if (input.isNull() || operations.empty())
        return input;

    const QImage source = input.convertToFormat(QImage::Format_ARGB32);
    QImage output(source.size(), QImage::Format_ARGB32);

    for (int y = 0; y < output.height(); ++y) {
        auto* dst = reinterpret_cast<QRgb*>(output.scanLine(y));
        for (int x = 0; x < output.width(); ++x) {
            QPointF sample(x, y);
            // Compose maps in reverse order so the final sampling coordinate
            // is always evaluated against the original source image.
            for (auto it = operations.rbegin(); it != operations.rend(); ++it) {
                if (!it->enabled)
                    continue;

                const bool hasEffect = it->mode == WarpMode::Push
                    ? (std::abs(it->displacement.x()) > 1e-5 ||
                       std::abs(it->displacement.y()) > 1e-5)
                    : std::abs(it->horizontalAmount) > 1e-5;
                if (hasEffect)
                    sample = inverseMap(sample, *it);
            }
            dst[x] = sampleBilinear(source, sample.x(), sample.y());
        }
    }
    return output;
}
