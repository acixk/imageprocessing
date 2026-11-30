#include "mainwindow.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPixmap>
#include <QSplashScreen>

namespace {
QPixmap createSplashPixmap() {
    QPixmap pix(460, 240);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);

    QLinearGradient bgGrad(0, 0, pix.width(), pix.height());
    bgGrad.setColorAt(0.0, QColor(33, 37, 41));
    bgGrad.setColorAt(1.0, QColor(52, 58, 64));
    painter.setBrush(bgGrad);
    painter.setPen(QPen(QColor(0, 173, 181), 2));
    painter.drawRoundedRect(pix.rect().adjusted(1, 1, -1, -1), 14, 14);

    QFont titleFont = painter.font();
    titleFont.setPointSize(17);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(Qt::white);
    painter.drawText(QRect(28, 48, 404, 42), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("桌面影像處理程式 v1"));

    QFont subFont = painter.font();
    subFont.setPointSize(10);
    subFont.setBold(false);
    painter.setFont(subFont);
    painter.setPen(QColor(0, 210, 218));
    painter.drawText(QRect(28, 90, 404, 28), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("Desktop Image Editor v1"));

    QFont statusFont = painter.font();
    statusFont.setPointSize(9);
    painter.setFont(statusFont);
    painter.setPen(QColor(206, 212, 218));
    painter.drawText(QRect(28, 184, 404, 30), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("正在載入主視窗與空白影像顯示區..."));

    return pix;
}
} // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QSplashScreen splash(createSplashPixmap());
    splash.show();
    app.processEvents();

    QElapsedTimer timer;
    timer.start();

    MainWindow window;
    while (timer.elapsed() < 550) {
        app.processEvents();
    }

    window.show();
    splash.finish(&window);

    return QApplication::exec();
}