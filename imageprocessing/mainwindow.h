#pragma once

#include "imagetransform.h"

#include <QImage>
#include <QMainWindow>
#include <QPoint>
#include <QRect>
#include <QStack>
#include <QString>
#include <QTranslator>

class QAction;
class QCheckBox;
class QCloseEvent;
class QComboBox;
class QDockWidget;
class QEvent;
class QGroupBox;
class HistogramWindow;
class QLabel;
class QMenu;
class QPushButton;
class QScrollArea;
class QSlider;
class QSpinBox;
class QStackedWidget;
class QToolBar;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    // 檔案流程
    void onNewBlankImage();
    void onOpenImage();
    bool onSaveImage();
    bool onSaveImageAs();

    // 編輯流程 - 復原與重設
    void onUndo();
    void onResetImage();

    // 編輯流程 - 更改顏色（亮度/對比 + 改色模式）
    void onColorPreviewChanged();
    void onApplyColorAdjustments();

    // 編輯流程 - 更改像素
    void onApplyPixelChange();

    // 編輯流程 - 幾何轉換、縮放、透明度與裁減
    void onRotateCw90();
    void onRotateCcw90();
    void onRotate180();
    void onFlipHorizontal();
    void onFlipVertical();
    void onRotateAnglePreviewChanged();
    void onApplyRotation();

    void onScalePreviewChanged();
    void onApplyScale();

    void onOpacityPreviewChanged();
    void onApplyOpacity();

    void onCropRectChanged();
    void onResetCropRect();
    void onApplyCrop();

    // 編輯流程 - 直方圖
    void onShowHistogram();

    // 系統與輔助
    void onSwitchLanguage(const QString &langCode);
    void onOpenSettingsDialog();
    void onOpenTutorialDialog();
    void onOpenDesignSummaryDialog();

private:
    void createActions();
    void createMenusAndToolBars();
    void createCentralCanvas();
    void createTransformDock();
    void createColorDock();
    void createPixelDock();
    void retranslateUi();

    void loadSettings();
    void saveSettings();

    bool isSupportedExtension(const QString &filePath) const;
    bool loadAndValidateImage(const QString &filePath, QImage &outImage, QString &errorReason) const;
    void setWorkingImage(const QImage &img, bool pushUndo = true, bool markModified = true);
    void commitActivePreviews();
    void resetAllControlValues();
    void resetColorControlValues();
    void syncCropBounds();
    void clampCropBounds();
    void updateImageStatusLabel();
    QPixmap composeCanvasPixmap(const QImage &img) const;
    void refreshCanvasDisplay();
    void showEmptyDisplay(const QString &statusMessage = QString());
    void updateActionStates();
    bool maybeSaveChanges();
    void updateStatusPixelInfo(const QPoint &widgetPos);

    // 影像資料狀態（m_originalImage 永不被修改）
    QImage m_originalImage;
    QImage m_currentImage;
    QString m_currentFilePath;
    bool m_isModified = false;

    // 各項連續調整的預覽基準圖（避免滑桿/旋鈕來回拖曳累加失真）
    QImage m_baseColorImage;
    bool m_isAdjustingColor = false;

    QImage m_baseRotateImage;
    bool m_isAdjustingRotate = false;

    QImage m_baseScaleImage;
    bool m_isAdjustingScale = false;

    QImage m_baseOpacityImage;
    bool m_isAdjustingOpacity = false;

    QStack<QImage> m_undoStack;
    int m_maxUndoSteps = 20;

    // 偏好設定
    QString m_language = QStringLiteral("zh_TW");
    QString m_defaultSaveFormat = QStringLiteral("PNG");
    QTranslator m_translator;

    // 中央顯示區元件
    QStackedWidget *m_centralStack = nullptr;
    QWidget *m_emptyPage = nullptr;
    QLabel *m_emptyTitleLabel = nullptr;
    QLabel *m_emptyHintLabel = nullptr;
    QPushButton *m_emptyOpenBtn = nullptr;
    QPushButton *m_emptyNewBtn = nullptr;

    QScrollArea *m_scrollArea = nullptr;
    QLabel *m_canvasLabel = nullptr;

    // 狀態列元件
    QLabel *m_statusImageLabel = nullptr;
    QLabel *m_statusPixelLabel = nullptr;

    // Dock 1：幾何轉換、縮放、透明度與裁減
    QDockWidget *m_transformDock = nullptr;
    QGroupBox *m_dirGroup = nullptr;
    QPushButton *m_btnCcw90 = nullptr;
    QPushButton *m_btnCw90 = nullptr;
    QPushButton *m_btn180 = nullptr;
    QPushButton *m_btnFlipH = nullptr;
    QPushButton *m_btnFlipV = nullptr;
    QPushButton *m_btnStep30 = nullptr;
    QPushButton *m_btnStep60 = nullptr;
    QLabel *m_anglePreviewLabel = nullptr;
    QPushButton *m_btnSet30 = nullptr;
    QPushButton *m_btnSet60 = nullptr;
    QPushButton *m_applyRotBtn = nullptr;
    QSlider *m_rotateSlider = nullptr;
    QSpinBox *m_rotateSpin = nullptr;

    QGroupBox *m_scaleGroup = nullptr;
    QPushButton *m_applyScaleBtn = nullptr;
    QSlider *m_scaleSlider = nullptr;
    QSpinBox *m_scaleSpin = nullptr;

    QGroupBox *m_opacityGroup = nullptr;
    QLabel *m_opacityHintLabel = nullptr;
    QPushButton *m_applyOpacityBtn = nullptr;
    QSlider *m_opacitySlider = nullptr;
    QSpinBox *m_opacitySpin = nullptr;

    QGroupBox *m_cropGroup = nullptr;
    QCheckBox *m_cropOverlayCheck = nullptr;
    QLabel *m_cropWLabel = nullptr;
    QLabel *m_cropHLabel = nullptr;
    QSpinBox *m_cropXSpin = nullptr;
    QSpinBox *m_cropYSpin = nullptr;
    QSpinBox *m_cropWSpin = nullptr;
    QSpinBox *m_cropHSpin = nullptr;
    QPushButton *m_resetCropBtn = nullptr;
    QPushButton *m_applyCropBtn = nullptr;
    bool m_isDraggingCrop = false;
    QPoint m_cropDragStart;

    // Dock 2：更改顏色
    QDockWidget *m_colorDock = nullptr;
    QLabel *m_brightnessLabel = nullptr;
    QLabel *m_contrastLabel = nullptr;
    QLabel *m_colorModeLabel = nullptr;
    QLabel *m_hueLabel = nullptr;
    QLabel *m_satLabel = nullptr;
    QPushButton *m_applyColorBtn = nullptr;
    QSlider *m_brightnessSlider = nullptr;
    QSpinBox *m_brightnessSpin = nullptr;
    QSlider *m_contrastSlider = nullptr;
    QSpinBox *m_contrastSpin = nullptr;
    QComboBox *m_colorModeCombo = nullptr;
    QSlider *m_hueSlider = nullptr;
    QSpinBox *m_hueSpin = nullptr;
    QSlider *m_satSlider = nullptr;
    QSpinBox *m_satSpin = nullptr;

    // Dock 3：更改像素
    QDockWidget *m_pixelDock = nullptr;
    QPushButton *m_applyPixelBtn = nullptr;
    QSpinBox *m_pixelXSpin = nullptr;
    QSpinBox *m_pixelYSpin = nullptr;
    QSpinBox *m_pixelRSpin = nullptr;
    QSpinBox *m_pixelGSpin = nullptr;
    QSpinBox *m_pixelBSpin = nullptr;

    // 選單與動作
    QMenu *m_fileMenu = nullptr;
    QMenu *m_editMenu = nullptr;
    QMenu *m_imageMenu = nullptr;
    QMenu *m_langMenu = nullptr;
    QMenu *m_helpMenu = nullptr;
    QToolBar *m_mainToolBar = nullptr;

    QAction *m_newAct = nullptr;
    QAction *m_openAct = nullptr;
    QAction *m_saveAct = nullptr;
    QAction *m_saveAsAct = nullptr;
    QAction *m_exitAct = nullptr;

    QAction *m_undoAct = nullptr;
    QAction *m_resetAct = nullptr;
    QAction *m_settingsAct = nullptr;

    QAction *m_rotateCwAct = nullptr;
    QAction *m_rotateCcwAct = nullptr;
    QAction *m_flipHAct = nullptr;
    QAction *m_flipVAct = nullptr;
    QAction *m_histogramAct = nullptr;

    HistogramWindow *m_histogramWindow = nullptr;

    QAction *m_transformDockAct = nullptr;
    QAction *m_colorDockAct = nullptr;
    QAction *m_pixelDockAct = nullptr;

    QAction *m_langZhTwAct = nullptr;
    QAction *m_langEnUsAct = nullptr;
    QAction *m_tutorialAct = nullptr;
    QAction *m_designSummaryAct = nullptr;
};