#include "imagetransform.h"

#include <QColor>
#include <QTransform>
#include <algorithm>
#include <cmath>

namespace {
QImage ensureArgb32(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    if (src.format() == QImage::Format_ARGB32) {
        return src.copy();
    }
    return src.convertToFormat(QImage::Format_ARGB32);
}
} // namespace

QImage ImageTransform::rotateClockwise90(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    QTransform tf;
    tf.rotate(90.0);
    return src.transformed(tf, Qt::SmoothTransformation);
}

QImage ImageTransform::rotateCounterClockwise90(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    QTransform tf;
    tf.rotate(-90.0);
    return src.transformed(tf, Qt::SmoothTransformation);
}

QImage ImageTransform::rotate180(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    QTransform tf;
    tf.rotate(180.0);
    return src.transformed(tf, Qt::SmoothTransformation);
}

QImage ImageTransform::flipHorizontal(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    return src.flipped(Qt::Horizontal);
}

QImage ImageTransform::flipVertical(const QImage &src) {
    if (src.isNull()) {
        return QImage();
    }
    return src.flipped(Qt::Vertical);
}

QImage ImageTransform::rotateAngle(const QImage &src, double angleDegrees) {
    if (src.isNull()) {
        return QImage();
    }
    const QImage argb = ensureArgb32(src);
    if (std::abs(angleDegrees) < 1e-6) {
        return argb;
    }

    QTransform tf;
    tf.rotate(angleDegrees);
    return argb.transformed(tf, Qt::SmoothTransformation);
}

QImage ImageTransform::scaleByPercent(const QImage &src, int percent) {
    if (src.isNull()) {
        return QImage();
    }
    const int clampedPercent = std::clamp(percent, 10, 400);
    if (clampedPercent == 100) {
        return src.copy();
    }

    const int newWidth = std::max(1, static_cast<int>(std::lround(src.width() * (clampedPercent / 100.0))));
    const int newHeight = std::max(1, static_cast<int>(std::lround(src.height() * (clampedPercent / 100.0))));

    return src.scaled(newWidth, newHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

QImage ImageTransform::setOpacity(const QImage &src, int opacityPercent) {
    if (src.isNull()) {
        return QImage();
    }

    const int clampedOpacity = std::clamp(opacityPercent, 0, 100);
    const double alphaScale = clampedOpacity / 100.0;

    QImage result = ensureArgb32(src);
    for (int y = 0; y < result.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < result.width(); ++x) {
            const QRgb px = line[x];
            const int origAlpha = qAlpha(px);
            const int newAlpha = std::clamp(static_cast<int>(std::lround(origAlpha * alphaScale)), 0, 255);
            line[x] = qRgba(qRed(px), qGreen(px), qBlue(px), newAlpha);
        }
    }
    return result;
}

QImage ImageTransform::crop(const QImage &src, const QRect &cropRect) {
    if (src.isNull()) {
        return QImage();
    }
    const QRect bounds(0, 0, src.width(), src.height());
    const QRect validRect = cropRect.normalized().intersected(bounds);
    if (!validRect.isValid() || validRect.width() <= 0 || validRect.height() <= 0) {
        return QImage();
    }
    return src.copy(validRect);
}

QImage ImageTransform::adjustColorMode(const QImage &src,
                                       ColorMode mode,
                                       int hueShift,
                                       int saturationShift) {
    if (src.isNull()) {
        return QImage();
    }

    QImage result = ensureArgb32(src);
    if (mode == ColorMode::None) {
        return result;
    }

    for (int y = 0; y < result.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < result.width(); ++x) {
            const QRgb px = line[x];
            const int a = qAlpha(px);
            int r = qRed(px);
            int g = qGreen(px);
            int b = qBlue(px);

            switch (mode) {
            case ColorMode::HueSaturation: {
                QColor c(r, g, b);
                int h = 0, s = 0, v = 0;
                c.getHsv(&h, &s, &v);
                if (h < 0) {
                    h = 0;
                }
                h = (h + hueShift) % 360;
                if (h < 0) {
                    h += 360;
                }
                s = std::clamp(s + static_cast<int>(std::lround(saturationShift * 2.55)), 0, 255);
                c.setHsv(h, s, v);
                r = c.red();
                g = c.green();
                b = c.blue();
                break;
            }
            case ColorMode::Grayscale: {
                const int gray = qGray(r, g, b);
                r = gray;
                g = gray;
                b = gray;
                break;
            }
            case ColorMode::Invert: {
                r = 255 - r;
                g = 255 - g;
                b = 255 - b;
                break;
            }
            case ColorMode::WarmTone: {
                r = std::clamp(r + 30, 0, 255);
                g = std::clamp(g + 10, 0, 255);
                b = std::clamp(b - 25, 0, 255);
                break;
            }
            case ColorMode::CoolTone: {
                r = std::clamp(r - 25, 0, 255);
                g = std::clamp(g + 5, 0, 255);
                b = std::clamp(b + 30, 0, 255);
                break;
            }
            case ColorMode::Sepia: {
                const int nr = std::clamp(static_cast<int>(std::lround(0.393 * r + 0.769 * g + 0.189 * b)), 0, 255);
                const int ng = std::clamp(static_cast<int>(std::lround(0.349 * r + 0.686 * g + 0.168 * b)), 0, 255);
                const int nb = std::clamp(static_cast<int>(std::lround(0.272 * r + 0.534 * g + 0.131 * b)), 0, 255);
                r = nr;
                g = ng;
                b = nb;
                break;
            }
            case ColorMode::None:
                break;
            }

            line[x] = qRgba(r, g, b, a);
        }
    }

    return result;
}