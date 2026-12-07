#include "Geometry.h"
#include <algorithm>
#include <cmath>

namespace Geometry {
int hit(QPoint p, QSize size, int band) {
    if (!QRect(QPoint(), size).contains(p)) return None;
    const int x = std::min(band, std::max(1, size.width() / 3));
    const int y = std::min(band, std::max(1, size.height() / 3));
    const int horizontal = p.x() < x ? Left : (p.x() >= size.width() - x ? Right : None);
    const int vertical = p.y() < y ? Top : (p.y() >= size.height() - y ? Bottom : None);
    return horizontal | vertical;
}

QSizeF sizeForManualWindow(QSize media, QSize reference) {
    if (media.isEmpty() || reference.isEmpty()) return {};
    const double widthRatio = double(reference.width()) / media.width();
    const double heightRatio = double(reference.height()) / media.height();
    const double areaScale = std::sqrt(widthRatio * heightRatio);
    // Match the chosen window's area, with a bound for panoramas and tall strips.
    const double edgeScale = double(std::max(reference.width(), reference.height())) /
                             std::max(media.width(), media.height());
    return QSizeF(media) * std::min(areaScale, edgeScale);
}

QRect place(QSizeF pixels, double dpr, QRect work, QPoint center, double fraction, bool original) {
    if (pixels.isEmpty() || work.isEmpty()) return {};
    QSizeF logical = pixels / std::max(0.1, dpr);
    if (!original) {
        const double scale = std::min({1.0, work.width() * fraction / logical.width(),
                                       work.height() * fraction / logical.height()});
        logical *= scale;
    }
    const QSize size = logical.toSize().expandedTo(QSize(1, 1));
    QRect result(QPoint(), size);
    result.moveCenter(center);
    // Keep the upper-left edge accessible even for an explicit 1:1 enlargement.
    result.moveLeft(std::clamp(result.x(), work.x(), std::max(work.x(), work.right() - size.width() + 1)));
    result.moveTop(std::clamp(result.y(), work.y(), std::max(work.y(), work.bottom() - size.height() + 1)));
    return result;
}

QRect resize(QRect proposed, QRect initial, int edge, double aspect, QSize limit, int minimum) {
    if (!(aspect > 0) || !std::isfinite(aspect) || limit.isEmpty()) return proposed;
    const bool horizontal = edge & (Left | Right);
    const bool vertical = edge & (Top | Bottom);
    double w = proposed.width();
    if (!horizontal) w = proposed.height() * aspect;
    else if (vertical) {
        // Project the pointer onto the aspect diagonal, including mostly vertical corner drags.
        const double slope = 1.0 / aspect;
        w = (proposed.width() + proposed.height() * slope) / (1 + slope * slope);
    }
    const double maxWidth = std::min<double>(limit.width(), limit.height() * aspect);
    const double minWidth = std::min(maxWidth, std::max<double>(minimum, minimum * aspect));
    w = std::clamp(w, minWidth, maxWidth);
    const QSize size(std::max(1, qRound(w)), std::max(1, qRound(w / aspect)));
    QRect result(QPoint(), size);
    result.moveCenter(initial.center());
    if (edge & Left) result.moveRight(initial.right());
    if (edge & Right) result.moveLeft(initial.left());
    if (edge & Top) result.moveBottom(initial.bottom());
    if (edge & Bottom) result.moveTop(initial.top());
    return result;
}
}
