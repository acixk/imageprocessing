#pragma once

#include <QWidget>
#include <array>

class QImage;
class QPaintEvent;

// 獨立的「直方圖」視窗：讀取影像像素統計 0~255 灰階分布，並以白底黑長條繪製顯示
class HistogramWindow : public QWidget {
    Q_OBJECT

public:
    explicit HistogramWindow(QWidget *parent = nullptr);
    ~HistogramWindow() override = default;

    // 讀取影像像素並計算灰階直方圖（0 ~ 255 共 256 階）
    static std::array<int, 256> calculate(const QImage &image, int *outMaxCount = nullptr);

    // 設定要顯示直方圖的影像並觸發畫面重繪
    void setImage(const QImage &image);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    // 以白底、黑色直條由下往上繪製 0 ~ 255 像素分布
    void paintEvent(QPaintEvent *event) override;

private:
    std::array<int, 256> m_bins{};
    int m_maxCount = 0;
};
