#pragma once

#include <QImage>
#include <QRect>

class ImageTransform {
public:
    enum class ColorMode {
        None = 0,
        HueSaturation,
        Grayscale,
        Invert,
        WarmTone,
        CoolTone,
        Sepia
    };

    // 1. 轉換圖片方向（固定角度、鏡像、任意角度如 30° / 60°）
    static QImage rotateClockwise90(const QImage &src);
    static QImage rotateCounterClockwise90(const QImage &src);
    static QImage rotate180(const QImage &src);
    static QImage flipHorizontal(const QImage &src);
    static QImage flipVertical(const QImage &src);
    static QImage rotateAngle(const QImage &src, double angleDegrees);

    // 2. 圖片放大縮小（百分比 10% ~ 400%）
    static QImage scaleByPercent(const QImage &src, int percent);

    // 3. 修改圖片透明度（opacityPercent: 0 = 全透明, 100 = 完全不透明）
    static QImage setOpacity(const QImage &src, int opacityPercent);

    // 4. 將圖片裁減
    static QImage crop(const QImage &src, const QRect &cropRect);

    // 5. 更改圖片顏色
    static QImage adjustColorMode(const QImage &src,
                                  ColorMode mode,
                                  int hueShift = 0,
                                  int saturationShift = 0);
};