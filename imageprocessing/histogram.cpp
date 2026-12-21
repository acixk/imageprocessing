#include "histogram.h"

#include <QColor>
#include <QImage>
#include <QPaintEvent>
#include <QPainter>
#include <QRectF>
#include <algorithm>

HistogramWindow::HistogramWindow(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle(QStringLiteral("直方圖"));
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
    resize(sizeHint());
}

std::array<int, 256> HistogramWindow::calculate(const QImage &image, int *outMaxCount) {
    std::array<int, 256> bins{};
    int maxCount = 0;

    if (image.isNull()) {
        if (outMaxCount) {
            *outMaxCount = 0;
        }
        return bins;
    }

    // 統一轉為 32 位元 ARGB/RGB 格式，避免非 4-byte 格式用 QRgb* 讀取造成錯位或越界
    const QImage argb = (image.format() == QImage::Format_ARGB32 ||
                         image.format() == QImage::Format_RGB32)
                            ? image
                            : image.convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < argb.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(argb.constScanLine(y));
        for (int x = 0; x < argb.width(); ++x) {
            const QRgb px = line[x];
            const int gray = std::clamp(qGray(qRed(px), qGreen(px), qBlue(px)), 0, 255);
            const int count = ++bins[static_cast<std::size_t>(gray)];
            if (count > maxCount) {
                maxCount = count;
            }
        }
    }

    if (outMaxCount) {
        *outMaxCount = maxCount;
    }
    return bins;
}

void HistogramWindow::setImage(const QImage &image) {
    m_bins = calculate(image, &m_maxCount);
    update();
}

QSize HistogramWindow::sizeHint() const {
    return QSize(360, 260);
}

QSize HistogramWindow::minimumSizeHint() const {
    return QSize(256, 140);
}

void HistogramWindow::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), Qt::white);

    constexpr double marginX = 16.0;
    const double plotWidth = static_cast<double>(width()) - marginX * 2.0;
    const double h = static_cast<double>(height());
    if (m_maxCount <= 0 || plotWidth <= 0.0 || h <= 0.0) {
        return;
    }

    const double binWidth = plotWidth / 256.0;

    for (std::size_t i = 0; i < m_bins.size(); ++i) {
        if (m_bins[i] <= 0) {
            continue;
        }
        const double barHeight = (static_cast<double>(m_bins[i]) / m_maxCount) * h;
        const double x0 = marginX + i * binWidth;
        const double x1 = marginX + (i + 1) * binWidth;
        const double drawW = std::max(1.0, x1 - x0);
        painter.fillRect(QRectF(x0, h - barHeight, drawW, barHeight), Qt::black);
    }
}
