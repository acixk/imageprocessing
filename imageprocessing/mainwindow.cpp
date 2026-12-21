#include "histogram.h"
#include "mainwindow.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabWidget>
#include <QTextBrowser>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    loadSettings();
    onSwitchLanguage(m_language);

    createActions();
    createMenusAndToolBars();
    createCentralCanvas();
    createTransformDock();
    createColorDock();
    createPixelDock();

    m_statusImageLabel = new QLabel(this);
    m_statusPixelLabel = new QLabel(this);
    statusBar()->addPermanentWidget(m_statusImageLabel);
    statusBar()->addPermanentWidget(m_statusPixelLabel);

    retranslateUi();
    refreshCanvasDisplay();
    updateActionStates();
    resize(1240, 780);
}

void MainWindow::loadSettings() {
    QSettings settings(QStringLiteral("MyStudio"), QStringLiteral("QtImageEditorV1"));
    m_language = settings.value(QStringLiteral("language"), QStringLiteral("zh_TW")).toString();
    m_defaultSaveFormat = settings.value(QStringLiteral("defaultSaveFormat"), QStringLiteral("PNG")).toString();
    m_maxUndoSteps = settings.value(QStringLiteral("maxUndoSteps"), 20).toInt();
}

void MainWindow::saveSettings() {
    QSettings settings(QStringLiteral("MyStudio"), QStringLiteral("QtImageEditorV1"));
    settings.setValue(QStringLiteral("language"), m_language);
    settings.setValue(QStringLiteral("defaultSaveFormat"), m_defaultSaveFormat);
    settings.setValue(QStringLiteral("maxUndoSteps"), m_maxUndoSteps);
}

void MainWindow::onSwitchLanguage(const QString &langCode) {
    m_language = langCode;
    qApp->removeTranslator(&m_translator);

    const QString qmPath = QStringLiteral(":/i18n/app_%1.qm").arg(langCode);
    if (QFile::exists(qmPath) && m_translator.load(qmPath)) {
        qApp->installTranslator(&m_translator);
    }

    if (m_langZhTwAct) m_langZhTwAct->setChecked(m_language == QStringLiteral("zh_TW"));
    if (m_langEnUsAct) m_langEnUsAct->setChecked(m_language == QStringLiteral("en_US"));

    retranslateUi();
    saveSettings();
}

void MainWindow::changeEvent(QEvent *event) {
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::createActions() {
    QStyle *st = style();

    m_newAct = new QAction(st->standardIcon(QStyle::SP_FileIcon), QString(), this);
    m_newAct->setShortcut(QKeySequence::New);
    connect(m_newAct, &QAction::triggered, this, &MainWindow::onNewBlankImage);

    m_openAct = new QAction(st->standardIcon(QStyle::SP_DialogOpenButton), QString(), this);
    m_openAct->setShortcut(QKeySequence::Open);
    connect(m_openAct, &QAction::triggered, this, &MainWindow::onOpenImage);

    m_saveAct = new QAction(st->standardIcon(QStyle::SP_DialogSaveButton), QString(), this);
    m_saveAct->setShortcut(QKeySequence::Save);
    connect(m_saveAct, &QAction::triggered, this, &MainWindow::onSaveImage);

    m_saveAsAct = new QAction(st->standardIcon(QStyle::SP_DriveFDIcon), QString(), this);
    m_saveAsAct->setShortcut(QKeySequence::SaveAs);
    connect(m_saveAsAct, &QAction::triggered, this, &MainWindow::onSaveImageAs);

    m_exitAct = new QAction(st->standardIcon(QStyle::SP_DialogCloseButton), QString(), this);
    m_exitAct->setShortcut(QKeySequence::Quit);
    connect(m_exitAct, &QAction::triggered, this, &QWidget::close);

    m_undoAct = new QAction(st->standardIcon(QStyle::SP_ArrowBack), QString(), this);
    m_undoAct->setShortcut(QKeySequence::Undo);
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::onUndo);

    m_resetAct = new QAction(st->standardIcon(QStyle::SP_BrowserReload), QString(), this);
    connect(m_resetAct, &QAction::triggered, this, &MainWindow::onResetImage);

    m_settingsAct = new QAction(st->standardIcon(QStyle::SP_ComputerIcon), QString(), this);
    connect(m_settingsAct, &QAction::triggered, this, &MainWindow::onOpenSettingsDialog);

    // 幾何快捷動作
    m_rotateCwAct = new QAction(QString(), this);
    connect(m_rotateCwAct, &QAction::triggered, this, &MainWindow::onRotateCw90);

    m_rotateCcwAct = new QAction(QString(), this);
    connect(m_rotateCcwAct, &QAction::triggered, this, &MainWindow::onRotateCcw90);

    m_flipHAct = new QAction(QString(), this);
    connect(m_flipHAct, &QAction::triggered, this, &MainWindow::onFlipHorizontal);

    m_flipVAct = new QAction(QString(), this);
    connect(m_flipVAct, &QAction::triggered, this, &MainWindow::onFlipVertical);

    m_histogramAct = new QAction(QString(), this);
    connect(m_histogramAct, &QAction::triggered, this, &MainWindow::onShowHistogram);

    m_langZhTwAct = new QAction(QStringLiteral("繁體中文"), this);
    m_langZhTwAct->setCheckable(true);
    connect(m_langZhTwAct, &QAction::triggered, this, [this]() { onSwitchLanguage(QStringLiteral("zh_TW")); });

    m_langEnUsAct = new QAction(QStringLiteral("English"), this);
    m_langEnUsAct->setCheckable(true);
    connect(m_langEnUsAct, &QAction::triggered, this, [this]() { onSwitchLanguage(QStringLiteral("en_US")); });

    auto *langGroup = new QActionGroup(this);
    langGroup->addAction(m_langZhTwAct);
    langGroup->addAction(m_langEnUsAct);
    langGroup->setExclusive(true);
    m_langZhTwAct->setChecked(m_language == QStringLiteral("zh_TW"));
    m_langEnUsAct->setChecked(m_language == QStringLiteral("en_US"));

    m_tutorialAct = new QAction(st->standardIcon(QStyle::SP_DialogHelpButton), QString(), this);
    m_tutorialAct->setShortcut(QKeySequence::HelpContents);
    connect(m_tutorialAct, &QAction::triggered, this, &MainWindow::onOpenTutorialDialog);

    m_designSummaryAct = new QAction(st->standardIcon(QStyle::SP_FileDialogContentsView), QString(), this);
    connect(m_designSummaryAct, &QAction::triggered, this, &MainWindow::onOpenDesignSummaryDialog);
}

void MainWindow::createMenusAndToolBars() {
    m_fileMenu = menuBar()->addMenu(QString());
    m_fileMenu->addAction(m_newAct);
    m_fileMenu->addAction(m_openAct);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_saveAct);
    m_fileMenu->addAction(m_saveAsAct);
    m_fileMenu->addSeparator();
    m_fileMenu->addAction(m_exitAct);

    m_editMenu = menuBar()->addMenu(QString());
    m_editMenu->addAction(m_undoAct);
    m_editMenu->addAction(m_resetAct);
    m_editMenu->addSeparator();
    m_editMenu->addAction(m_settingsAct);

    m_imageMenu = menuBar()->addMenu(QString());
    m_imageMenu->addAction(m_rotateCwAct);
    m_imageMenu->addAction(m_rotateCcwAct);
    m_imageMenu->addAction(m_flipHAct);
    m_imageMenu->addAction(m_flipVAct);
    m_imageMenu->addSeparator();

    m_langMenu = menuBar()->addMenu(QString());
    m_langMenu->addAction(m_langZhTwAct);
    m_langMenu->addAction(m_langEnUsAct);

    m_helpMenu = menuBar()->addMenu(QString());
    m_helpMenu->addAction(m_tutorialAct);
    m_helpMenu->addAction(m_designSummaryAct);

    m_mainToolBar = addToolBar(QString());
    m_mainToolBar->setObjectName(QStringLiteral("MainToolBar"));
    m_mainToolBar->addAction(m_newAct);
    m_mainToolBar->addAction(m_openAct);
    m_mainToolBar->addAction(m_saveAct);
    m_mainToolBar->addAction(m_saveAsAct);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_undoAct);
    m_mainToolBar->addAction(m_resetAct);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_rotateCcwAct);
    m_mainToolBar->addAction(m_rotateCwAct);
    m_mainToolBar->addAction(m_histogramAct);
    m_mainToolBar->addSeparator();
    m_mainToolBar->addAction(m_settingsAct);
    m_mainToolBar->addAction(m_tutorialAct);
    m_mainToolBar->addAction(m_designSummaryAct);
}

void MainWindow::createCentralCanvas() {
    m_centralStack = new QStackedWidget(this);

    // 頁面 0：空白影像顯示區
    m_emptyPage = new QWidget(m_centralStack);
    m_emptyPage->setStyleSheet(QStringLiteral("background-color: #2b2f36;"));

    auto *emptyLayout = new QVBoxLayout(m_emptyPage);
    emptyLayout->setAlignment(Qt::AlignCenter);

    auto *guideCard = new QFrame(m_emptyPage);
    guideCard->setFixedSize(440, 240);
    guideCard->setStyleSheet(QStringLiteral(
        "QFrame {"
        "  border: 2px dashed #6c757d;"
        "  border-radius: 12px;"
        "  background-color: #343a40;"
        "}"
        ));

    auto *cardLayout = new QVBoxLayout(guideCard);
    cardLayout->setAlignment(Qt::AlignCenter);
    cardLayout->setSpacing(12);
    cardLayout->setContentsMargins(24, 24, 24, 24);

    m_emptyTitleLabel = new QLabel(guideCard);
    m_emptyTitleLabel->setAlignment(Qt::AlignCenter);
    m_emptyTitleLabel->setStyleSheet(QStringLiteral(
        "border: none; color: #f8f9fa; font-size: 16px; font-weight: bold;"
        ));

    m_emptyHintLabel = new QLabel(guideCard);
    m_emptyHintLabel->setAlignment(Qt::AlignCenter);
    m_emptyHintLabel->setStyleSheet(QStringLiteral(
        "border: none; color: #adb5bd; font-size: 12px;"
        ));

    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);

    m_emptyOpenBtn = new QPushButton(style()->standardIcon(QStyle::SP_DialogOpenButton), QString(), guideCard);
    m_emptyOpenBtn->setMinimumHeight(34);
    m_emptyOpenBtn->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background-color: #00adb5; color: #ffffff; border: none;"
        "  border-radius: 6px; padding: 6px 16px; font-weight: bold;"
        "}"
        "QPushButton:hover { background-color: #00c4cd; }"
        ));
    connect(m_emptyOpenBtn, &QPushButton::clicked, this, &MainWindow::onOpenImage);

    m_emptyNewBtn = new QPushButton(style()->standardIcon(QStyle::SP_FileIcon), QString(), guideCard);
    m_emptyNewBtn->setMinimumHeight(34);
    m_emptyNewBtn->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "  background-color: #495057; color: #f8f9fa; border: 1px solid #6c757d;"
        "  border-radius: 6px; padding: 6px 16px;"
        "}"
        "QPushButton:hover { background-color: #5c636a; }"
        ));
    connect(m_emptyNewBtn, &QPushButton::clicked, this, &MainWindow::onNewBlankImage);

    btnRow->addWidget(m_emptyOpenBtn);
    btnRow->addWidget(m_emptyNewBtn);

    cardLayout->addWidget(m_emptyTitleLabel);
    cardLayout->addWidget(m_emptyHintLabel);
    cardLayout->addSpacing(4);
    cardLayout->addLayout(btnRow);

    emptyLayout->addWidget(guideCard);

    // 頁面 1：影像畫布捲動區
    m_scrollArea = new QScrollArea(m_centralStack);
    m_scrollArea->setAlignment(Qt::AlignCenter);
    m_scrollArea->setStyleSheet(QStringLiteral("QScrollArea { background-color: #2b2f36; border: none; }"));

    m_canvasLabel = new QLabel(m_scrollArea);
    m_canvasLabel->setAlignment(Qt::AlignCenter);
    m_canvasLabel->setMouseTracking(true);
    m_canvasLabel->setStyleSheet(QStringLiteral("border: 1px solid #555b64; background-color: transparent;"));
    m_canvasLabel->installEventFilter(this);

    m_scrollArea->setWidget(m_canvasLabel);

    m_centralStack->addWidget(m_emptyPage);
    m_centralStack->addWidget(m_scrollArea);
    setCentralWidget(m_centralStack);
}

void MainWindow::createTransformDock() {
    m_transformDock = new QDockWidget(this);
    m_transformDock->setObjectName(QStringLiteral("TransformDock"));
    m_transformDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto *scrollContainer = new QScrollArea(m_transformDock);
    scrollContainer->setWidgetResizable(true);
    scrollContainer->setFrameShape(QFrame::NoFrame);

    auto *panel = new QWidget(scrollContainer);
    auto *mainLayout = new QVBoxLayout(panel);
    mainLayout->setSpacing(10);

    // --- 1. 轉換圖片方向（含 90° / 180° / 鏡像 / 30° / 60° / 任意角度） ---
    m_dirGroup = new QGroupBox(panel);
    auto *dirLayout = new QVBoxLayout(m_dirGroup);

    auto *quickGrid = new QGridLayout();
    m_btnCcw90 = new QPushButton(m_dirGroup);
    m_btnCw90 = new QPushButton(m_dirGroup);
    m_btn180 = new QPushButton(m_dirGroup);
    m_btnFlipH = new QPushButton(m_dirGroup);
    m_btnFlipV = new QPushButton(m_dirGroup);
    m_btnStep30 = new QPushButton(QStringLiteral("+30°"), m_dirGroup);
    m_btnStep60 = new QPushButton(QStringLiteral("+60°"), m_dirGroup);

    quickGrid->addWidget(m_btnCcw90, 0, 0);
    quickGrid->addWidget(m_btnCw90, 0, 1);
    quickGrid->addWidget(m_btn180, 1, 0);
    quickGrid->addWidget(m_btnFlipH, 1, 1);
    quickGrid->addWidget(m_btnFlipV, 2, 0);
    quickGrid->addWidget(m_btnStep30, 2, 1);
    quickGrid->addWidget(m_btnStep60, 3, 0, 1, 2);

    auto *angleRow = new QHBoxLayout();
    m_rotateSlider = new QSlider(Qt::Horizontal, m_dirGroup);
    m_rotateSlider->setRange(-360, 360);
    m_rotateSlider->setSingleStep(15);
    m_rotateSlider->setPageStep(30);

    m_rotateSpin = new QSpinBox(m_dirGroup);
    m_rotateSpin->setRange(-360, 360);
    m_rotateSpin->setSingleStep(15);
    m_rotateSpin->setSuffix(QStringLiteral("°"));
    angleRow->addWidget(m_rotateSlider);
    angleRow->addWidget(m_rotateSpin);

    auto *presetAngleRow = new QHBoxLayout();
    m_btnSet30 = new QPushButton(m_dirGroup);
    m_btnSet60 = new QPushButton(m_dirGroup);
    m_applyRotBtn = new QPushButton(m_dirGroup);
    m_applyRotBtn->setObjectName(QStringLiteral("ApplyRotBtn"));
    presetAngleRow->addWidget(m_btnSet30);
    presetAngleRow->addWidget(m_btnSet60);

    m_anglePreviewLabel = new QLabel(m_dirGroup);
    dirLayout->addLayout(quickGrid);
    dirLayout->addWidget(m_anglePreviewLabel);
    dirLayout->addLayout(angleRow);
    dirLayout->addLayout(presetAngleRow);
    dirLayout->addWidget(m_applyRotBtn);

    connect(m_btnCcw90, &QPushButton::clicked, this, &MainWindow::onRotateCcw90);
    connect(m_btnCw90, &QPushButton::clicked, this, &MainWindow::onRotateCw90);
    connect(m_btn180, &QPushButton::clicked, this, &MainWindow::onRotate180);
    connect(m_btnFlipH, &QPushButton::clicked, this, &MainWindow::onFlipHorizontal);
    connect(m_btnFlipV, &QPushButton::clicked, this, &MainWindow::onFlipVertical);
    connect(m_btnStep30, &QPushButton::clicked, this, [this]() {
        m_rotateSpin->setValue(m_rotateSpin->value() + 30);
    });
    connect(m_btnStep60, &QPushButton::clicked, this, [this]() {
        m_rotateSpin->setValue(m_rotateSpin->value() + 60);
    });
    connect(m_btnSet30, &QPushButton::clicked, this, [this]() { m_rotateSpin->setValue(30); });
    connect(m_btnSet60, &QPushButton::clicked, this, [this]() { m_rotateSpin->setValue(60); });

    connect(m_rotateSlider, &QSlider::valueChanged, m_rotateSpin, &QSpinBox::setValue);
    connect(m_rotateSpin, qOverload<int>(&QSpinBox::valueChanged), m_rotateSlider, &QSlider::setValue);
    connect(m_rotateSlider, &QSlider::valueChanged, this, &MainWindow::onRotateAnglePreviewChanged);
    connect(m_applyRotBtn, &QPushButton::clicked, this, &MainWindow::onApplyRotation);

    // --- 2. 圖片放大縮小 ---
    m_scaleGroup = new QGroupBox(panel);
    auto *scaleLayout = new QVBoxLayout(m_scaleGroup);

    auto *scaleRow = new QHBoxLayout();
    m_scaleSlider = new QSlider(Qt::Horizontal, m_scaleGroup);
    m_scaleSlider->setRange(10, 400);
    m_scaleSlider->setValue(100);

    m_scaleSpin = new QSpinBox(m_scaleGroup);
    m_scaleSpin->setRange(10, 400);
    m_scaleSpin->setValue(100);
    m_scaleSpin->setSuffix(QStringLiteral("%"));
    scaleRow->addWidget(m_scaleSlider);
    scaleRow->addWidget(m_scaleSpin);

    auto *scalePresetRow = new QHBoxLayout();
    auto *btnScale50 = new QPushButton(QStringLiteral("50%"), m_scaleGroup);
    auto *btnScale100 = new QPushButton(QStringLiteral("100%"), m_scaleGroup);
    auto *btnScale150 = new QPushButton(QStringLiteral("150%"), m_scaleGroup);
    auto *btnScale200 = new QPushButton(QStringLiteral("200%"), m_scaleGroup);
    scalePresetRow->addWidget(btnScale50);
    scalePresetRow->addWidget(btnScale100);
    scalePresetRow->addWidget(btnScale150);
    scalePresetRow->addWidget(btnScale200);

    m_applyScaleBtn = new QPushButton(m_scaleGroup);
    m_applyScaleBtn->setObjectName(QStringLiteral("ApplyScaleBtn"));

    scaleLayout->addLayout(scaleRow);
    scaleLayout->addLayout(scalePresetRow);
    scaleLayout->addWidget(m_applyScaleBtn);

    connect(btnScale50, &QPushButton::clicked, this, [this]() { m_scaleSpin->setValue(50); });
    connect(btnScale100, &QPushButton::clicked, this, [this]() { m_scaleSpin->setValue(100); });
    connect(btnScale150, &QPushButton::clicked, this, [this]() { m_scaleSpin->setValue(150); });
    connect(btnScale200, &QPushButton::clicked, this, [this]() { m_scaleSpin->setValue(200); });
    connect(m_scaleSlider, &QSlider::valueChanged, m_scaleSpin, &QSpinBox::setValue);
    connect(m_scaleSpin, qOverload<int>(&QSpinBox::valueChanged), m_scaleSlider, &QSlider::setValue);
    connect(m_scaleSlider, &QSlider::valueChanged, this, &MainWindow::onScalePreviewChanged);
    connect(m_applyScaleBtn, &QPushButton::clicked, this, &MainWindow::onApplyScale);

    // --- 3. 修改圖片透明度 ---
    m_opacityGroup = new QGroupBox(panel);
    auto *opacityLayout = new QVBoxLayout(m_opacityGroup);

    auto *opacityRow = new QHBoxLayout();
    m_opacitySlider = new QSlider(Qt::Horizontal, m_opacityGroup);
    m_opacitySlider->setRange(0, 100);
    m_opacitySlider->setValue(100);

    m_opacitySpin = new QSpinBox(m_opacityGroup);
    m_opacitySpin->setRange(0, 100);
    m_opacitySpin->setValue(100);
    m_opacitySpin->setSuffix(QStringLiteral("%"));
    opacityRow->addWidget(m_opacitySlider);
    opacityRow->addWidget(m_opacitySpin);

    m_applyOpacityBtn = new QPushButton(m_opacityGroup);
    m_applyOpacityBtn->setObjectName(QStringLiteral("ApplyOpacityBtn"));

    m_opacityHintLabel = new QLabel(m_opacityGroup);
    opacityLayout->addWidget(m_opacityHintLabel);
    opacityLayout->addLayout(opacityRow);
    opacityLayout->addWidget(m_applyOpacityBtn);

    connect(m_opacitySlider, &QSlider::valueChanged, m_opacitySpin, &QSpinBox::setValue);
    connect(m_opacitySpin, qOverload<int>(&QSpinBox::valueChanged), m_opacitySlider, &QSlider::setValue);
    connect(m_opacitySlider, &QSlider::valueChanged, this, &MainWindow::onOpacityPreviewChanged);
    connect(m_applyOpacityBtn, &QPushButton::clicked, this, &MainWindow::onApplyOpacity);

    // --- 4. 將圖片裁減 ---
    m_cropGroup = new QGroupBox(panel);
    auto *cropLayout = new QVBoxLayout(m_cropGroup);

    m_cropOverlayCheck = new QCheckBox(m_cropGroup);
    m_cropOverlayCheck->setChecked(false);

    auto *cropGrid = new QGridLayout();
    m_cropXSpin = new QSpinBox(m_cropGroup);
    m_cropYSpin = new QSpinBox(m_cropGroup);
    m_cropWSpin = new QSpinBox(m_cropGroup);
    m_cropHSpin = new QSpinBox(m_cropGroup);

    m_cropXSpin->setRange(0, 99999);
    m_cropYSpin->setRange(0, 99999);
    m_cropWSpin->setRange(1, 99999);
    m_cropHSpin->setRange(1, 99999);

    m_cropWLabel = new QLabel(m_cropGroup);
    m_cropHLabel = new QLabel(m_cropGroup);

    cropGrid->addWidget(new QLabel(QStringLiteral("X:"), m_cropGroup), 0, 0);
    cropGrid->addWidget(m_cropXSpin, 0, 1);
    cropGrid->addWidget(new QLabel(QStringLiteral("Y:"), m_cropGroup), 0, 2);
    cropGrid->addWidget(m_cropYSpin, 0, 3);
    cropGrid->addWidget(m_cropWLabel, 1, 0);
    cropGrid->addWidget(m_cropWSpin, 1, 1);
    cropGrid->addWidget(m_cropHLabel, 1, 2);
    cropGrid->addWidget(m_cropHSpin, 1, 3);

    auto *cropBtnRow = new QHBoxLayout();
    m_resetCropBtn = new QPushButton(m_cropGroup);
    m_applyCropBtn = new QPushButton(m_cropGroup);
    m_applyCropBtn->setObjectName(QStringLiteral("ApplyCropBtn"));
    cropBtnRow->addWidget(m_resetCropBtn);
    cropBtnRow->addWidget(m_applyCropBtn);

    cropLayout->addWidget(m_cropOverlayCheck);
    cropLayout->addLayout(cropGrid);
    cropLayout->addLayout(cropBtnRow);

    connect(m_cropOverlayCheck, &QCheckBox::toggled, this, &MainWindow::refreshCanvasDisplay);
    connect(m_cropXSpin, qOverload<int>(&QSpinBox::valueChanged), this, &MainWindow::onCropRectChanged);
    connect(m_cropYSpin, qOverload<int>(&QSpinBox::valueChanged), this, &MainWindow::onCropRectChanged);
    connect(m_cropWSpin, qOverload<int>(&QSpinBox::valueChanged), this, &MainWindow::onCropRectChanged);
    connect(m_cropHSpin, qOverload<int>(&QSpinBox::valueChanged), this, &MainWindow::onCropRectChanged);
    connect(m_resetCropBtn, &QPushButton::clicked, this, &MainWindow::onResetCropRect);
    connect(m_applyCropBtn, &QPushButton::clicked, this, &MainWindow::onApplyCrop);

    mainLayout->addWidget(m_dirGroup);
    mainLayout->addWidget(m_scaleGroup);
    mainLayout->addWidget(m_opacityGroup);
    mainLayout->addWidget(m_cropGroup);
    mainLayout->addStretch();

    scrollContainer->setWidget(panel);
    m_transformDock->setWidget(scrollContainer);
    addDockWidget(Qt::LeftDockWidgetArea, m_transformDock);

    m_transformDockAct = m_transformDock->toggleViewAction();
    m_imageMenu->addAction(m_transformDockAct);
}

void MainWindow::createColorDock() {
    m_colorDock = new QDockWidget(this);
    m_colorDock->setObjectName(QStringLiteral("ColorDock"));
    m_colorDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto *panel = new QWidget(m_colorDock);
    auto *layout = new QVBoxLayout(panel);

    auto *brightRow = new QHBoxLayout();
    m_brightnessSlider = new QSlider(Qt::Horizontal, panel);
    m_brightnessSlider->setRange(-100, 100);
    m_brightnessSpin = new QSpinBox(panel);
    m_brightnessSpin->setRange(-100, 100);
    brightRow->addWidget(m_brightnessSlider);
    brightRow->addWidget(m_brightnessSpin);

    auto *contrastRow = new QHBoxLayout();
    m_contrastSlider = new QSlider(Qt::Horizontal, panel);
    m_contrastSlider->setRange(-100, 100);
    m_contrastSpin = new QSpinBox(panel);
    m_contrastSpin->setRange(-100, 100);
    contrastRow->addWidget(m_contrastSlider);
    contrastRow->addWidget(m_contrastSpin);

    m_colorModeCombo = new QComboBox(panel);
    m_colorModeCombo->addItem(QStringLiteral("無濾鏡 (None)"), static_cast<int>(ImageTransform::ColorMode::None));
    m_colorModeCombo->addItem(QStringLiteral("色相／飽和度 (Hue / Saturation)"), static_cast<int>(ImageTransform::ColorMode::HueSaturation));
    m_colorModeCombo->addItem(QStringLiteral("灰階 (Grayscale)"), static_cast<int>(ImageTransform::ColorMode::Grayscale));
    m_colorModeCombo->addItem(QStringLiteral("反色 (Invert)"), static_cast<int>(ImageTransform::ColorMode::Invert));
    m_colorModeCombo->addItem(QStringLiteral("暖色調 (Warm Tone)"), static_cast<int>(ImageTransform::ColorMode::WarmTone));
    m_colorModeCombo->addItem(QStringLiteral("冷色調 (Cool Tone)"), static_cast<int>(ImageTransform::ColorMode::CoolTone));
    m_colorModeCombo->addItem(QStringLiteral("復古褐色 (Sepia)"), static_cast<int>(ImageTransform::ColorMode::Sepia));

    auto *hueRow = new QHBoxLayout();
    m_hueSlider = new QSlider(Qt::Horizontal, panel);
    m_hueSlider->setRange(-180, 180);
    m_hueSpin = new QSpinBox(panel);
    m_hueSpin->setRange(-180, 180);
    m_hueSpin->setSuffix(QStringLiteral("°"));
    hueRow->addWidget(m_hueSlider);
    hueRow->addWidget(m_hueSpin);

    auto *satRow = new QHBoxLayout();
    m_satSlider = new QSlider(Qt::Horizontal, panel);
    m_satSlider->setRange(-100, 100);
    m_satSpin = new QSpinBox(panel);
    m_satSpin->setRange(-100, 100);
    satRow->addWidget(m_satSlider);
    satRow->addWidget(m_satSpin);

    m_applyColorBtn = new QPushButton(panel);
    m_applyColorBtn->setObjectName(QStringLiteral("ApplyColorBtn"));

    m_brightnessLabel = new QLabel(panel);
    m_contrastLabel = new QLabel(panel);
    m_colorModeLabel = new QLabel(panel);
    m_hueLabel = new QLabel(panel);
    m_satLabel = new QLabel(panel);

    layout->addWidget(m_brightnessLabel);
    layout->addLayout(brightRow);
    layout->addWidget(m_contrastLabel);
    layout->addLayout(contrastRow);
    layout->addWidget(m_colorModeLabel);
    layout->addWidget(m_colorModeCombo);
    layout->addWidget(m_hueLabel);
    layout->addLayout(hueRow);
    layout->addWidget(m_satLabel);
    layout->addLayout(satRow);
    layout->addWidget(m_applyColorBtn);
    layout->addStretch();

    m_colorDock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, m_colorDock);

    m_colorDockAct = m_colorDock->toggleViewAction();
    m_imageMenu->addAction(m_colorDockAct);

    connect(m_brightnessSlider, &QSlider::valueChanged, m_brightnessSpin, &QSpinBox::setValue);
    connect(m_brightnessSpin, qOverload<int>(&QSpinBox::valueChanged), m_brightnessSlider, &QSlider::setValue);
    connect(m_contrastSlider, &QSlider::valueChanged, m_contrastSpin, &QSpinBox::setValue);
    connect(m_contrastSpin, qOverload<int>(&QSpinBox::valueChanged), m_contrastSlider, &QSlider::setValue);
    connect(m_hueSlider, &QSlider::valueChanged, m_hueSpin, &QSpinBox::setValue);
    connect(m_hueSpin, qOverload<int>(&QSpinBox::valueChanged), m_hueSlider, &QSlider::setValue);
    connect(m_satSlider, &QSlider::valueChanged, m_satSpin, &QSpinBox::setValue);
    connect(m_satSpin, qOverload<int>(&QSpinBox::valueChanged), m_satSlider, &QSlider::setValue);

    connect(m_brightnessSlider, &QSlider::valueChanged, this, &MainWindow::onColorPreviewChanged);
    connect(m_contrastSlider, &QSlider::valueChanged, this, &MainWindow::onColorPreviewChanged);
    connect(m_colorModeCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, &MainWindow::onColorPreviewChanged);
    connect(m_hueSlider, &QSlider::valueChanged, this, &MainWindow::onColorPreviewChanged);
    connect(m_satSlider, &QSlider::valueChanged, this, &MainWindow::onColorPreviewChanged);
    connect(m_applyColorBtn, &QPushButton::clicked, this, &MainWindow::onApplyColorAdjustments);
}

void MainWindow::createPixelDock() {
    m_pixelDock = new QDockWidget(this);
    m_pixelDock->setObjectName(QStringLiteral("PixelDock"));
    m_pixelDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto *panel = new QWidget(m_pixelDock);
    auto *layout = new QFormLayout(panel);

    m_pixelXSpin = new QSpinBox(panel);
    m_pixelXSpin->setRange(0, 99999);
    m_pixelYSpin = new QSpinBox(panel);
    m_pixelYSpin->setRange(0, 99999);

    m_pixelRSpin = new QSpinBox(panel);
    m_pixelRSpin->setRange(0, 255);
    m_pixelGSpin = new QSpinBox(panel);
    m_pixelGSpin->setRange(0, 255);
    m_pixelBSpin = new QSpinBox(panel);
    m_pixelBSpin->setRange(0, 255);

    m_applyPixelBtn = new QPushButton(panel);
    m_applyPixelBtn->setObjectName(QStringLiteral("ApplyPixelBtn"));

    layout->addRow(QStringLiteral("X:"), m_pixelXSpin);
    layout->addRow(QStringLiteral("Y:"), m_pixelYSpin);
    layout->addRow(QStringLiteral("R:"), m_pixelRSpin);
    layout->addRow(QStringLiteral("G:"), m_pixelGSpin);
    layout->addRow(QStringLiteral("B:"), m_pixelBSpin);
    layout->addRow(m_applyPixelBtn);

    m_pixelDock->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, m_pixelDock);

    m_pixelDockAct = m_pixelDock->toggleViewAction();
    m_imageMenu->addAction(m_pixelDockAct);

    connect(m_applyPixelBtn, &QPushButton::clicked, this, &MainWindow::onApplyPixelChange);
}

void MainWindow::retranslateUi() {
    const bool isZh = (m_language == QStringLiteral("zh_TW"));

    setWindowTitle(isZh ? QStringLiteral("桌面影像處理程式 v1") : QStringLiteral("Desktop Image Editor v1"));

    if (m_fileMenu) m_fileMenu->setTitle(isZh ? QStringLiteral("檔案(&F)") : QStringLiteral("File(&F)"));
    if (m_editMenu) m_editMenu->setTitle(isZh ? QStringLiteral("編輯(&E)") : QStringLiteral("Edit(&E)"));
    if (m_imageMenu) m_imageMenu->setTitle(isZh ? QStringLiteral("影像(&I)") : QStringLiteral("Image(&I)"));
    if (m_langMenu) m_langMenu->setTitle(isZh ? QStringLiteral("語言(&L)") : QStringLiteral("Language(&L)"));
    if (m_helpMenu) m_helpMenu->setTitle(isZh ? QStringLiteral("說明(&H)") : QStringLiteral("Help(&H)"));
    if (m_mainToolBar) m_mainToolBar->setWindowTitle(isZh ? QStringLiteral("主工具列") : QStringLiteral("Main Toolbar"));

    if (m_newAct) m_newAct->setText(isZh ? QStringLiteral("新增空白影像") : QStringLiteral("New Blank Image"));
    if (m_openAct) m_openAct->setText(isZh ? QStringLiteral("開啟影像...") : QStringLiteral("Open Image..."));
    if (m_saveAct) m_saveAct->setText(isZh ? QStringLiteral("儲存") : QStringLiteral("Save"));
    if (m_saveAsAct) m_saveAsAct->setText(isZh ? QStringLiteral("另存新檔...") : QStringLiteral("Save As..."));
    if (m_exitAct) m_exitAct->setText(isZh ? QStringLiteral("結束") : QStringLiteral("Exit"));

    if (m_undoAct) m_undoAct->setText(isZh ? QStringLiteral("復原") : QStringLiteral("Undo"));
    if (m_resetAct) m_resetAct->setText(isZh ? QStringLiteral("重設為原圖") : QStringLiteral("Reset to Original"));
    if (m_settingsAct) m_settingsAct->setText(isZh ? QStringLiteral("設定選單...") : QStringLiteral("Settings..."));

    if (m_rotateCwAct) m_rotateCwAct->setText(isZh ? QStringLiteral("順時針 90°") : QStringLiteral("Rotate CW 90°"));
    if (m_rotateCcwAct) m_rotateCcwAct->setText(isZh ? QStringLiteral("逆時針 90°") : QStringLiteral("Rotate CCW 90°"));
    if (m_flipHAct) m_flipHAct->setText(isZh ? QStringLiteral("水平翻轉") : QStringLiteral("Flip Horizontal"));
    if (m_flipVAct) m_flipVAct->setText(isZh ? QStringLiteral("垂直翻轉") : QStringLiteral("Flip Vertical"));
    if (m_histogramAct) m_histogramAct->setText(isZh ? QStringLiteral("直方圖") : QStringLiteral("Histogram"));
    if (m_histogramWindow) m_histogramWindow->setWindowTitle(isZh ? QStringLiteral("直方圖") : QStringLiteral("Histogram"));

    if (m_transformDock) m_transformDock->setWindowTitle(isZh ? QStringLiteral("幾何轉換與透明度") : QStringLiteral("Transform & Opacity"));
    if (m_colorDock) m_colorDock->setWindowTitle(isZh ? QStringLiteral("更改顏色") : QStringLiteral("Color Adjustment"));
    if (m_pixelDock) m_pixelDock->setWindowTitle(isZh ? QStringLiteral("更改像素") : QStringLiteral("Pixel Edit"));

    // Dock 1：幾何轉換、縮放、透明度與裁減
    if (m_dirGroup) m_dirGroup->setTitle(isZh ? QStringLiteral("1. 轉換方向 (Orientation & Rotation)") : QStringLiteral("1. Orientation & Rotation"));
    if (m_btnCcw90) m_btnCcw90->setText(isZh ? QStringLiteral("逆時針 90°") : QStringLiteral("Rotate CCW 90°"));
    if (m_btnCw90) m_btnCw90->setText(isZh ? QStringLiteral("順時針 90°") : QStringLiteral("Rotate CW 90°"));
    if (m_btn180) m_btn180->setText(isZh ? QStringLiteral("旋轉 180°") : QStringLiteral("Rotate 180°"));
    if (m_btnFlipH) m_btnFlipH->setText(isZh ? QStringLiteral("水平翻轉") : QStringLiteral("Flip Horizontal"));
    if (m_btnFlipV) m_btnFlipV->setText(isZh ? QStringLiteral("垂直翻轉") : QStringLiteral("Flip Vertical"));
    if (m_btnStep30) m_btnStep30->setText(isZh ? QStringLiteral("+30° 旋轉") : QStringLiteral("+30° Step"));
    if (m_btnStep60) m_btnStep60->setText(isZh ? QStringLiteral("+60° 旋轉") : QStringLiteral("+60° Step"));
    if (m_anglePreviewLabel) m_anglePreviewLabel->setText(isZh ? QStringLiteral("任意角度預覽（如 30° 轉 60°）：") : QStringLiteral("Angle preview (e.g. 30° to 60°):"));
    if (m_btnSet30) m_btnSet30->setText(isZh ? QStringLiteral("設為 30°") : QStringLiteral("Set 30°"));
    if (m_btnSet60) m_btnSet60->setText(isZh ? QStringLiteral("設為 60°") : QStringLiteral("Set 60°"));
    if (m_applyRotBtn) m_applyRotBtn->setText(isZh ? QStringLiteral("套用角度旋轉") : QStringLiteral("Apply Rotation"));

    if (m_scaleGroup) m_scaleGroup->setTitle(isZh ? QStringLiteral("2. 放大縮小 (Scale)") : QStringLiteral("2. Scale"));
    if (m_applyScaleBtn) m_applyScaleBtn->setText(isZh ? QStringLiteral("套用縮放") : QStringLiteral("Apply Scale"));

    if (m_opacityGroup) m_opacityGroup->setTitle(isZh ? QStringLiteral("3. 修改透明度 (Opacity)") : QStringLiteral("3. Opacity"));
    if (m_opacityHintLabel) m_opacityHintLabel->setText(isZh ? QStringLiteral("不透明度 (0% 全透明 ~ 100% 不透明)：") : QStringLiteral("Opacity (0% transparent ~ 100% opaque):"));
    if (m_applyOpacityBtn) m_applyOpacityBtn->setText(isZh ? QStringLiteral("套用透明度") : QStringLiteral("Apply Opacity"));

    if (m_cropGroup) m_cropGroup->setTitle(isZh ? QStringLiteral("4. 圖片裁減 (Crop)") : QStringLiteral("4. Crop"));
    if (m_cropOverlayCheck) m_cropOverlayCheck->setText(isZh ? QStringLiteral("顯示裁減框並允許畫布拖曳框選") : QStringLiteral("Show crop box & drag on canvas"));
    if (m_cropWLabel) m_cropWLabel->setText(isZh ? QStringLiteral("寬 W:") : QStringLiteral("W:"));
    if (m_cropHLabel) m_cropHLabel->setText(isZh ? QStringLiteral("高 H:") : QStringLiteral("H:"));
    if (m_resetCropBtn) m_resetCropBtn->setText(isZh ? QStringLiteral("選取全圖") : QStringLiteral("Select All"));
    if (m_applyCropBtn) m_applyCropBtn->setText(isZh ? QStringLiteral("套用裁減") : QStringLiteral("Apply Crop"));

    // Dock 2：更改顏色
    if (m_brightnessLabel) m_brightnessLabel->setText(isZh ? QStringLiteral("亮度 (Brightness)") : QStringLiteral("Brightness"));
    if (m_contrastLabel) m_contrastLabel->setText(isZh ? QStringLiteral("對比 (Contrast)") : QStringLiteral("Contrast"));
    if (m_colorModeLabel) m_colorModeLabel->setText(isZh ? QStringLiteral("色彩模式 (Color Mode)") : QStringLiteral("Color Mode"));
    if (m_hueLabel) m_hueLabel->setText(isZh ? QStringLiteral("色相偏移 (Hue Shift)") : QStringLiteral("Hue Shift"));
    if (m_satLabel) m_satLabel->setText(isZh ? QStringLiteral("飽和度 (Saturation)") : QStringLiteral("Saturation"));
    if (m_colorModeCombo && m_colorModeCombo->count() >= 7) {
        m_colorModeCombo->setItemText(0, isZh ? QStringLiteral("無濾鏡 (None)") : QStringLiteral("None"));
        m_colorModeCombo->setItemText(1, isZh ? QStringLiteral("色相／飽和度 (Hue / Saturation)") : QStringLiteral("Hue / Saturation"));
        m_colorModeCombo->setItemText(2, isZh ? QStringLiteral("灰階 (Grayscale)") : QStringLiteral("Grayscale"));
        m_colorModeCombo->setItemText(3, isZh ? QStringLiteral("反色 (Invert)") : QStringLiteral("Invert"));
        m_colorModeCombo->setItemText(4, isZh ? QStringLiteral("暖色調 (Warm Tone)") : QStringLiteral("Warm Tone"));
        m_colorModeCombo->setItemText(5, isZh ? QStringLiteral("冷色調 (Cool Tone)") : QStringLiteral("Cool Tone"));
        m_colorModeCombo->setItemText(6, isZh ? QStringLiteral("復古褐色 (Sepia)") : QStringLiteral("Sepia"));
    }
    if (m_applyColorBtn) {
        m_applyColorBtn->setText(isZh ? QStringLiteral("套用色彩調整") : QStringLiteral("Apply Color"));
    }

    // Dock 3：更改像素
    if (m_applyPixelBtn) {
        m_applyPixelBtn->setText(isZh ? QStringLiteral("套用單點像素") : QStringLiteral("Apply Pixel"));
    }

    if (m_tutorialAct) m_tutorialAct->setText(isZh ? QStringLiteral("使用教學") : QStringLiteral("Tutorial"));
    if (m_designSummaryAct) m_designSummaryAct->setText(isZh ? QStringLiteral("AI 設計摘要") : QStringLiteral("AI Design Summary"));

    if (m_emptyTitleLabel) {
        m_emptyTitleLabel->setText(isZh ? QStringLiteral("空白影像顯示區") : QStringLiteral("Blank Image Display Area"));
    }
    if (m_emptyHintLabel) {
        m_emptyHintLabel->setText(isZh
                                      ? QStringLiteral("目前尚無影像\n請開啟 PNG / JPG / BMP 圖片或建立空白影像")
                                      : QStringLiteral("No image loaded\nOpen a PNG/JPG/BMP image or create a blank one"));
    }
    if (m_emptyOpenBtn) {
        m_emptyOpenBtn->setText(isZh ? QStringLiteral("開啟影像") : QStringLiteral("Open Image"));
    }
    if (m_emptyNewBtn) {
        m_emptyNewBtn->setText(isZh ? QStringLiteral("新增空白影像") : QStringLiteral("New Blank Image"));
    }

    if (m_statusImageLabel) {
        if (m_currentImage.isNull()) {
            m_statusImageLabel->setText(isZh ? QStringLiteral("影像: 無") : QStringLiteral("Image: None"));
        } else {
            updateImageStatusLabel();
        }
    }
    if (m_statusPixelLabel && m_currentImage.isNull()) {
        m_statusPixelLabel->setText(isZh ? QStringLiteral("座標: (-, -) | RGBA: (-, -, -, -)")
                                         : QStringLiteral("Pos: (-, -) | RGBA: (-, -, -, -)"));
    }
}

bool MainWindow::isSupportedExtension(const QString &filePath) const {
    const QString ext = QFileInfo(filePath).suffix().toLower();
    return ext == QStringLiteral("png") ||
           ext == QStringLiteral("jpg") ||
           ext == QStringLiteral("jpeg") ||
           ext == QStringLiteral("bmp");
}

bool MainWindow::loadAndValidateImage(const QString &filePath,
                                      QImage &outImage,
                                      QString &errorReason) const {
    const QFileInfo info(filePath);
    if (!info.exists() || !info.isFile()) {
        errorReason = QStringLiteral("找不到指定的檔案或路徑無效。");
        return false;
    }

    if (!isSupportedExtension(filePath)) {
        errorReason = QStringLiteral("僅支援 PNG、JPG 與 BMP 影像格式。");
        return false;
    }

    QImageReader reader(filePath);
    reader.setAutoTransform(true);
    const QImage loaded = reader.read();
    if (loaded.isNull()) {
        errorReason = reader.errorString().isEmpty()
        ? QStringLiteral("影像內容損毀或無法解碼。")
        : reader.errorString();
        return false;
    }

    outImage = loaded.convertToFormat(QImage::Format_ARGB32);
    if (outImage.isNull() || outImage.width() <= 0 || outImage.height() <= 0) {
        errorReason = QStringLiteral("轉換影像像素資料失敗。");
        return false;
    }

    return true;
}

void MainWindow::resetColorControlValues() {
    m_brightnessSlider->blockSignals(true);
    m_brightnessSpin->blockSignals(true);
    m_contrastSlider->blockSignals(true);
    m_contrastSpin->blockSignals(true);
    m_colorModeCombo->blockSignals(true);
    m_hueSlider->blockSignals(true);
    m_hueSpin->blockSignals(true);
    m_satSlider->blockSignals(true);
    m_satSpin->blockSignals(true);

    m_brightnessSlider->setValue(0);
    m_brightnessSpin->setValue(0);
    m_contrastSlider->setValue(0);
    m_contrastSpin->setValue(0);
    m_colorModeCombo->setCurrentIndex(0);
    m_hueSlider->setValue(0);
    m_hueSpin->setValue(0);
    m_satSlider->setValue(0);
    m_satSpin->setValue(0);

    m_brightnessSlider->blockSignals(false);
    m_brightnessSpin->blockSignals(false);
    m_contrastSlider->blockSignals(false);
    m_contrastSpin->blockSignals(false);
    m_colorModeCombo->blockSignals(false);
    m_hueSlider->blockSignals(false);
    m_hueSpin->blockSignals(false);
    m_satSlider->blockSignals(false);
    m_satSpin->blockSignals(false);
}

void MainWindow::resetAllControlValues() {
    m_isAdjustingColor = false;
    m_isAdjustingRotate = false;
    m_isAdjustingScale = false;
    m_isAdjustingOpacity = false;

    resetColorControlValues();

    m_rotateSlider->blockSignals(true);
    m_rotateSpin->blockSignals(true);
    m_rotateSlider->setValue(0);
    m_rotateSpin->setValue(0);
    m_rotateSlider->blockSignals(false);
    m_rotateSpin->blockSignals(false);

    m_scaleSlider->blockSignals(true);
    m_scaleSpin->blockSignals(true);
    m_scaleSlider->setValue(100);
    m_scaleSpin->setValue(100);
    m_scaleSlider->blockSignals(false);
    m_scaleSpin->blockSignals(false);

    m_opacitySlider->blockSignals(true);
    m_opacitySpin->blockSignals(true);
    m_opacitySlider->setValue(100);
    m_opacitySpin->setValue(100);
    m_opacitySlider->blockSignals(false);
    m_opacitySpin->blockSignals(false);
}

void MainWindow::commitActivePreviews() {
    if (m_isAdjustingColor) {
        onApplyColorAdjustments();
    }
    if (m_isAdjustingRotate) {
        onApplyRotation();
    }
    if (m_isAdjustingScale) {
        onApplyScale();
    }
    if (m_isAdjustingOpacity) {
        onApplyOpacity();
    }
}

void MainWindow::syncCropBounds() {
    if (m_currentImage.isNull() || !m_cropXSpin) {
        return;
    }
    const int w = m_currentImage.width();
    const int h = m_currentImage.height();

    m_cropXSpin->blockSignals(true);
    m_cropYSpin->blockSignals(true);
    m_cropWSpin->blockSignals(true);
    m_cropHSpin->blockSignals(true);

    m_cropXSpin->setRange(0, std::max(0, w - 1));
    m_cropYSpin->setRange(0, std::max(0, h - 1));
    m_cropWSpin->setRange(1, std::max(1, w));
    m_cropHSpin->setRange(1, std::max(1, h));

    m_cropXSpin->setValue(0);
    m_cropYSpin->setValue(0);
    m_cropWSpin->setValue(w);
    m_cropHSpin->setValue(h);

    m_cropXSpin->blockSignals(false);
    m_cropYSpin->blockSignals(false);
    m_cropWSpin->blockSignals(false);
    m_cropHSpin->blockSignals(false);
}

void MainWindow::onNewBlankImage() {
    if (!maybeSaveChanges()) {
        return;
    }

    QImage blank(640, 480, QImage::Format_ARGB32);
    blank.fill(Qt::white);

    // 保留原圖為不可變基準
    m_originalImage = blank.copy();
    m_currentFilePath.clear();
    m_undoStack.clear();
    resetAllControlValues();

    setWorkingImage(blank, false, false);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已建立 640x480 空白影像（原圖已保留）"), 3000);
}

void MainWindow::onOpenImage() {
    if (!maybeSaveChanges()) {
        return;
    }

    const QString filePath = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("開啟影像"),
        QString(),
        QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp)")
        );
    if (filePath.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("已取消開啟影像"), 2000);
        return;
    }

    QImage loadedImage;
    QString errorReason;
    if (!loadAndValidateImage(filePath, loadedImage, errorReason)) {
        QMessageBox::warning(
            this,
            QStringLiteral("無法開啟影像"),
            QStringLiteral("檔案「%1」無法載入。\n原因：%2")
                .arg(QFileInfo(filePath).fileName(), errorReason)
            );
        statusBar()->showMessage(QStringLiteral("開啟失敗：%1").arg(errorReason), 3000);
        return;
    }

    // m_originalImage 僅在此建立，之後任何變換皆不更動原圖
    m_originalImage = loadedImage.copy();
    m_currentFilePath = filePath;
    m_undoStack.clear();
    resetAllControlValues();

    setWorkingImage(loadedImage, false, false);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已載入：%1（原圖已保留）").arg(filePath), 3000);
}

bool MainWindow::onSaveImage() {
    if (m_currentImage.isNull()) {
        return false;
    }
    commitActivePreviews();

    if (m_currentFilePath.isEmpty()) {
        return onSaveImageAs();
    }
    if (!m_currentImage.save(m_currentFilePath)) {
        QMessageBox::warning(this, QStringLiteral("儲存失敗"), QStringLiteral("寫入檔案時發生錯誤。"));
        return false;
    }
    m_isModified = false;
    updateActionStates();
    statusBar()->showMessage(QStringLiteral("已儲存至：%1").arg(m_currentFilePath), 3000);
    return true;
}

bool MainWindow::onSaveImageAs() {
    if (m_currentImage.isNull()) {
        return false;
    }
    commitActivePreviews();

    const QString filter = QStringLiteral("PNG (*.png);;JPEG (*.jpg);;BMP (*.bmp)");
    QString filePath = QFileDialog::getSaveFileName(this, QStringLiteral("另存新檔"), QString(), filter);
    if (filePath.isEmpty()) {
        return false;
    }

    if (!filePath.contains(QLatin1Char('.'))) {
        filePath += QStringLiteral(".%1").arg(m_defaultSaveFormat.toLower());
    }

    if (!m_currentImage.save(filePath)) {
        QMessageBox::warning(this, QStringLiteral("另存失敗"), QStringLiteral("無法儲存影像檔案。"));
        return false;
    }

    m_currentFilePath = filePath;
    m_isModified = false;
    updateActionStates();
    statusBar()->showMessage(QStringLiteral("已另存為：%1").arg(filePath), 3000);
    return true;
}

bool MainWindow::maybeSaveChanges() {
    const bool hasPendingPreview = m_isAdjustingColor || m_isAdjustingRotate ||
                                   m_isAdjustingScale || m_isAdjustingOpacity;
    if ((!m_isModified && !hasPendingPreview) || m_currentImage.isNull()) {
        return true;
    }

    const QMessageBox::StandardButton ret = QMessageBox::warning(
        this,
        QStringLiteral("尚未儲存變更"),
        QStringLiteral("目前影像尚有未儲存的修改，是否要先儲存？"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save
        );

    if (ret == QMessageBox::Save) {
        return onSaveImage();
    }
    if (ret == QMessageBox::Cancel) {
        return false;
    }
    return true;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (maybeSaveChanges()) {
        saveSettings();
        event->accept();
    } else {
        event->ignore();
    }
}

void MainWindow::setWorkingImage(const QImage &img, bool pushUndo, bool markModified) {
    if (pushUndo && !m_currentImage.isNull()) {
        if (m_undoStack.size() >= m_maxUndoSteps) {
            m_undoStack.removeFirst();
        }
        m_undoStack.push(m_currentImage);
    }

    m_currentImage = img;
    if (markModified) {
        m_isModified = true;
    } else if (!pushUndo) {
        m_isModified = false;
    }

    refreshCanvasDisplay();
    updateActionStates();
}

QPixmap MainWindow::composeCanvasPixmap(const QImage &img) const {
    if (img.isNull()) {
        return QPixmap();
    }

    QPixmap canvas(img.size());
    canvas.fill(Qt::transparent);

    QPainter painter(&canvas);
    // 繪製透明背景棋盤格，使透明度變化在畫布上清楚可見
    constexpr int tile = 12;
    const QColor lightTile(235, 235, 235);
    const QColor darkTile(195, 195, 195);
    for (int y = 0; y < canvas.height(); y += tile) {
        for (int x = 0; x < canvas.width(); x += tile) {
            const bool isEven = ((x / tile) + (y / tile)) % 2 == 0;
            painter.fillRect(x, y, tile, tile, isEven ? lightTile : darkTile);
        }
    }

    painter.drawImage(0, 0, img);

    // 若開啟裁減框顯示，繪製虛線選取框
    if (m_cropOverlayCheck && m_cropOverlayCheck->isChecked() && m_cropXSpin) {
        const QRect cropRect(m_cropXSpin->value(),
                             m_cropYSpin->value(),
                             m_cropWSpin->value(),
                             m_cropHSpin->value());
        const QRect clipped = cropRect.intersected(QRect(0, 0, canvas.width(), canvas.height()));
        if (clipped.isValid()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(0, 173, 181), 2, Qt::DashLine));
            painter.drawRect(clipped.adjusted(0, 0, -1, -1));
        }
    }

    return canvas;
}

void MainWindow::clampCropBounds() {
    if (m_currentImage.isNull() || !m_cropXSpin) {
        return;
    }
    const int w = m_currentImage.width();
    const int h = m_currentImage.height();

    const int curX = std::clamp(m_cropXSpin->value(), 0, std::max(0, w - 1));
    const int curY = std::clamp(m_cropYSpin->value(), 0, std::max(0, h - 1));
    const int curW = std::clamp(m_cropWSpin->value(), 1, std::max(1, w - curX));
    const int curH = std::clamp(m_cropHSpin->value(), 1, std::max(1, h - curY));

    m_cropXSpin->blockSignals(true);
    m_cropYSpin->blockSignals(true);
    m_cropWSpin->blockSignals(true);
    m_cropHSpin->blockSignals(true);

    m_cropXSpin->setRange(0, std::max(0, w - 1));
    m_cropYSpin->setRange(0, std::max(0, h - 1));
    m_cropWSpin->setRange(1, std::max(1, w));
    m_cropHSpin->setRange(1, std::max(1, h));

    m_cropXSpin->setValue(curX);
    m_cropYSpin->setValue(curY);
    m_cropWSpin->setValue(curW);
    m_cropHSpin->setValue(curH);

    m_cropXSpin->blockSignals(false);
    m_cropYSpin->blockSignals(false);
    m_cropWSpin->blockSignals(false);
    m_cropHSpin->blockSignals(false);
}

void MainWindow::updateImageStatusLabel() {
    if (!m_statusImageLabel || m_currentImage.isNull()) {
        return;
    }
    const bool isZh = (m_language == QStringLiteral("zh_TW"));
    const QString displayName = m_currentFilePath.isEmpty()
                                    ? (isZh ? QStringLiteral("空白影像") : QStringLiteral("Blank Image"))
                                    : QFileInfo(m_currentFilePath).fileName();
    m_statusImageLabel->setText(
        (isZh ? QStringLiteral("檔名: %1 | 尺寸: %2 x %3 | 原圖: %4 x %5")
              : QStringLiteral("File: %1 | Size: %2 x %3 | Original: %4 x %5"))
            .arg(displayName)
            .arg(m_currentImage.width())
            .arg(m_currentImage.height())
            .arg(m_originalImage.width())
            .arg(m_originalImage.height())
        );
}

void MainWindow::refreshCanvasDisplay() {
    if (m_currentImage.isNull()) {
        showEmptyDisplay();
        return;
    }

    m_centralStack->setCurrentWidget(m_scrollArea);
    const QPixmap pix = composeCanvasPixmap(m_currentImage);
    m_canvasLabel->setPixmap(pix);
    m_canvasLabel->resize(pix.size());

    updateImageStatusLabel();

    if (m_histogramWindow && m_histogramWindow->isVisible()) {
        m_histogramWindow->setImage(m_originalImage);
    }
}

void MainWindow::showEmptyDisplay(const QString &statusMessage) {
    m_canvasLabel->setPixmap(QPixmap());
    m_canvasLabel->resize(0, 0);
    m_centralStack->setCurrentWidget(m_emptyPage);

    if (m_histogramWindow && m_histogramWindow->isVisible()) {
        m_histogramWindow->setImage(QImage());
    }

    retranslateUi();
    if (!statusMessage.isEmpty()) {
        statusBar()->showMessage(statusMessage, 3000);
    }
}

void MainWindow::onUndo() {
    const bool isZh = (m_language == QStringLiteral("zh_TW"));
    // 若正在預覽尚未套用，先取消目前預覽並還原基準圖，避免直接跳過基準圖多退一步
    if (m_isAdjustingColor || m_isAdjustingRotate || m_isAdjustingScale || m_isAdjustingOpacity) {
        if (m_isAdjustingColor) {
            m_currentImage = m_baseColorImage.copy();
        } else if (m_isAdjustingRotate) {
            m_currentImage = m_baseRotateImage.copy();
        } else if (m_isAdjustingScale) {
            m_currentImage = m_baseScaleImage.copy();
        } else if (m_isAdjustingOpacity) {
            m_currentImage = m_baseOpacityImage.copy();
        }
        resetAllControlValues();
        clampCropBounds();
        refreshCanvasDisplay();
        updateActionStates();
        statusBar()->showMessage(isZh ? QStringLiteral("已取消尚未套用的預覽")
                                      : QStringLiteral("Cancelled uncommitted preview"), 2000);
        return;
    }

    if (m_undoStack.isEmpty()) {
        return;
    }
    resetAllControlValues();
    m_currentImage = m_undoStack.pop();
    m_isModified = true;
    clampCropBounds();
    refreshCanvasDisplay();
    updateActionStates();
    statusBar()->showMessage(isZh ? QStringLiteral("已復原一步") : QStringLiteral("Undid last step"), 2000);
}

void MainWindow::onResetImage() {
    if (m_originalImage.isNull()) {
        return;
    }

    resetAllControlValues();
    // 複製原圖還原至工作圖，m_originalImage 本身維持不變
    setWorkingImage(m_originalImage.copy(), true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已重設為原始影像（原圖完整保留）"), 2500);
}

// --- 1. 轉換圖片方向 ---
void MainWindow::onRotateCw90() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();
    const QImage next = ImageTransform::rotateClockwise90(m_currentImage);
    setWorkingImage(next, true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已順時針旋轉 90°"), 2000);
}

void MainWindow::onRotateCcw90() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();
    const QImage next = ImageTransform::rotateCounterClockwise90(m_currentImage);
    setWorkingImage(next, true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已逆時針旋轉 90°"), 2000);
}

void MainWindow::onRotate180() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();
    const QImage next = ImageTransform::rotate180(m_currentImage);
    setWorkingImage(next, true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已旋轉 180°"), 2000);
}

void MainWindow::onFlipHorizontal() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();
    const QImage next = ImageTransform::flipHorizontal(m_currentImage);
    setWorkingImage(next, true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已水平翻轉"), 2000);
}

void MainWindow::onFlipVertical() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();
    const QImage next = ImageTransform::flipVertical(m_currentImage);
    setWorkingImage(next, true, true);
    syncCropBounds();
    statusBar()->showMessage(QStringLiteral("已垂直翻轉"), 2000);
}

void MainWindow::onRotateAnglePreviewChanged() {
    if (m_currentImage.isNull()) return;

    if (!m_isAdjustingRotate) {
        if (m_isAdjustingColor) onApplyColorAdjustments();
        if (m_isAdjustingScale) onApplyScale();
        if (m_isAdjustingOpacity) onApplyOpacity();
        m_baseRotateImage = m_currentImage.copy();
        m_isAdjustingRotate = true;
        updateActionStates();
    }

    const int angle = m_rotateSlider->value();
    // 每次皆從基準圖計算（例如 30° 改為 60° 時不會產生二次插值模糊）
    m_currentImage = ImageTransform::rotateAngle(m_baseRotateImage, static_cast<double>(angle));
    clampCropBounds();
    refreshCanvasDisplay();
}

void MainWindow::onApplyRotation() {
    if (!m_isAdjustingRotate || m_currentImage.isNull()) return;

    if (m_undoStack.size() >= m_maxUndoSteps) {
        m_undoStack.removeFirst();
    }
    m_undoStack.push(m_baseRotateImage);

    const int appliedAngle = m_rotateSpin->value();
    m_isAdjustingRotate = false;
    m_isModified = true;

    m_rotateSlider->blockSignals(true);
    m_rotateSpin->blockSignals(true);
    m_rotateSlider->setValue(0);
    m_rotateSpin->setValue(0);
    m_rotateSlider->blockSignals(false);
    m_rotateSpin->blockSignals(false);

    clampCropBounds();
    updateActionStates();
    statusBar()->showMessage(QStringLiteral("已套用旋轉 %1°").arg(appliedAngle), 2000);
}

// --- 2. 圖片放大縮小 ---
void MainWindow::onScalePreviewChanged() {
    if (m_currentImage.isNull()) return;

    if (!m_isAdjustingScale) {
        if (m_isAdjustingColor) onApplyColorAdjustments();
        if (m_isAdjustingRotate) onApplyRotation();
        if (m_isAdjustingOpacity) onApplyOpacity();
        m_baseScaleImage = m_currentImage.copy();
        m_isAdjustingScale = true;
        updateActionStates();
    }

    const int percent = m_scaleSlider->value();
    m_currentImage = ImageTransform::scaleByPercent(m_baseScaleImage, percent);
    clampCropBounds();
    refreshCanvasDisplay();
}

void MainWindow::onApplyScale() {
    if (!m_isAdjustingScale || m_currentImage.isNull()) return;

    if (m_undoStack.size() >= m_maxUndoSteps) {
        m_undoStack.removeFirst();
    }
    m_undoStack.push(m_baseScaleImage);

    const int appliedPercent = m_scaleSpin->value();
    m_isAdjustingScale = false;
    m_isModified = true;

    m_scaleSlider->blockSignals(true);
    m_scaleSpin->blockSignals(true);
    m_scaleSlider->setValue(100);
    m_scaleSpin->setValue(100);
    m_scaleSlider->blockSignals(false);
    m_scaleSpin->blockSignals(false);

    clampCropBounds();
    updateActionStates();
    statusBar()->showMessage(QStringLiteral("已套用縮放 %1%").arg(appliedPercent), 2000);
}

// --- 3. 修改圖片透明度 ---
void MainWindow::onOpacityPreviewChanged() {
    if (m_currentImage.isNull()) return;

    if (!m_isAdjustingOpacity) {
        if (m_isAdjustingColor) onApplyColorAdjustments();
        if (m_isAdjustingRotate) onApplyRotation();
        if (m_isAdjustingScale) onApplyScale();
        m_baseOpacityImage = m_currentImage.copy();
        m_isAdjustingOpacity = true;
        updateActionStates();
    }

    const int opacity = m_opacitySlider->value();
    m_currentImage = ImageTransform::setOpacity(m_baseOpacityImage, opacity);
    refreshCanvasDisplay();
}

void MainWindow::onApplyOpacity() {
    if (!m_isAdjustingOpacity || m_currentImage.isNull()) return;

    if (m_undoStack.size() >= m_maxUndoSteps) {
        m_undoStack.removeFirst();
    }
    m_undoStack.push(m_baseOpacityImage);

    const int appliedOpacity = m_opacitySpin->value();
    m_isAdjustingOpacity = false;
    m_isModified = true;

    m_opacitySlider->blockSignals(true);
    m_opacitySpin->blockSignals(true);
    m_opacitySlider->setValue(100);
    m_opacitySpin->setValue(100);
    m_opacitySlider->blockSignals(false);
    m_opacitySpin->blockSignals(false);

    updateActionStates();
    statusBar()->showMessage(QStringLiteral("已套用不透明度 %1%（與原圖透明度不同）").arg(appliedOpacity), 2500);
}

// --- 4. 將圖片裁減 ---
void MainWindow::onCropRectChanged() {
    if (m_currentImage.isNull()) return;
    if (m_cropOverlayCheck && m_cropOverlayCheck->isChecked()) {
        refreshCanvasDisplay();
    }
}

void MainWindow::onResetCropRect() {
    syncCropBounds();
    refreshCanvasDisplay();
}

void MainWindow::onApplyCrop() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();

    const QRect targetRect(m_cropXSpin->value(),
                           m_cropYSpin->value(),
                           m_cropWSpin->value(),
                           m_cropHSpin->value());
    const QImage cropped = ImageTransform::crop(m_currentImage, targetRect);
    if (cropped.isNull()) {
        QMessageBox::warning(this, QStringLiteral("裁減範圍無效"), QStringLiteral("請確認裁減區域位於影像範圍內。"));
        return;
    }

    setWorkingImage(cropped, true, true);
    syncCropBounds();
    statusBar()->showMessage(
        QStringLiteral("已完成裁減（新尺寸：%1 x %2）").arg(cropped.width()).arg(cropped.height()),
        2500
        );
}

// --- 5. 更改圖片顏色（亮度/對比 + 色彩模式） ---
void MainWindow::onColorPreviewChanged() {
    if (m_currentImage.isNull()) return;

    if (!m_isAdjustingColor) {
        if (m_isAdjustingRotate) onApplyRotation();
        if (m_isAdjustingScale) onApplyScale();
        if (m_isAdjustingOpacity) onApplyOpacity();
        m_baseColorImage = m_currentImage.copy();
        m_isAdjustingColor = true;
        updateActionStates();
    }

    const int brightness = m_brightnessSlider->value();
    const int contrast = m_contrastSlider->value();
    const double factor = (100.0 + contrast) / 100.0;

    QImage preview = m_baseColorImage.copy();
    for (int y = 0; y < preview.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(preview.scanLine(y));
        for (int x = 0; x < preview.width(); ++x) {
            const QRgb px = line[x];
            const int a = qAlpha(px);
            auto adjustChannel = [&](int ch) -> int {
                const double v = ((ch - 128.0) * factor + 128.0) + brightness;
                return std::clamp(static_cast<int>(std::lround(v)), 0, 255);
            };
            line[x] = qRgba(adjustChannel(qRed(px)),
                            adjustChannel(qGreen(px)),
                            adjustChannel(qBlue(px)),
                            a);
        }
    }

    const auto mode = static_cast<ImageTransform::ColorMode>(m_colorModeCombo->currentData().toInt());
    preview = ImageTransform::adjustColorMode(preview, mode, m_hueSlider->value(), m_satSlider->value());

    m_currentImage = preview;
    refreshCanvasDisplay();
}

void MainWindow::onApplyColorAdjustments() {
    if (!m_isAdjustingColor || m_currentImage.isNull()) return;

    if (m_undoStack.size() >= m_maxUndoSteps) {
        m_undoStack.removeFirst();
    }
    m_undoStack.push(m_baseColorImage);

    m_isAdjustingColor = false;
    m_isModified = true;
    resetColorControlValues();
    updateActionStates();
    statusBar()->showMessage(m_language == QStringLiteral("zh_TW")
                                 ? QStringLiteral("已套用色彩調整")
                                 : QStringLiteral("Applied color adjustments"), 2000);
}

void MainWindow::onApplyPixelChange() {
    if (m_currentImage.isNull()) return;
    commitActivePreviews();

    const int x = m_pixelXSpin->value();
    const int y = m_pixelYSpin->value();

    if (x < 0 || x >= m_currentImage.width() || y < 0 || y >= m_currentImage.height()) {
        QMessageBox::warning(
            this,
            QStringLiteral("座標超出範圍"),
            QStringLiteral("請輸入 0 ~ %1 的 X 與 0 ~ %2 的 Y。")
                .arg(m_currentImage.width() - 1)
                .arg(m_currentImage.height() - 1)
            );
        return;
    }

    QImage next = m_currentImage.copy();
    const int existingAlpha = qAlpha(next.pixel(x, y));
    next.setPixel(x, y, qRgba(m_pixelRSpin->value(), m_pixelGSpin->value(), m_pixelBSpin->value(), existingAlpha));

    setWorkingImage(next, true, true);
    statusBar()->showMessage(QStringLiteral("已更新像素 (%1, %2)").arg(x).arg(y), 2000);
}

void MainWindow::onShowHistogram() {
    if (m_originalImage.isNull()) {
        return;
    }

    if (!m_histogramWindow) {
        m_histogramWindow = new HistogramWindow(this);
        m_histogramWindow->setWindowTitle(m_language == QStringLiteral("zh_TW")
                                              ? QStringLiteral("直方圖")
                                              : QStringLiteral("Histogram"));
    }

    m_histogramWindow->setImage(m_originalImage);
    m_histogramWindow->show();
    m_histogramWindow->raise();
    m_histogramWindow->activateWindow();
}

void MainWindow::onOpenSettingsDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("設定選單"));
    auto *layout = new QFormLayout(&dlg);

    auto *formatCombo = new QComboBox(&dlg);
    formatCombo->addItems({QStringLiteral("PNG"), QStringLiteral("JPG"), QStringLiteral("BMP")});
    formatCombo->setCurrentText(m_defaultSaveFormat);

    auto *undoLimitSpin = new QSpinBox(&dlg);
    undoLimitSpin->setRange(1, 100);
    undoLimitSpin->setValue(m_maxUndoSteps);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    layout->addRow(QStringLiteral("預設存檔格式："), formatCombo);
    layout->addRow(QStringLiteral("復原步數上限："), undoLimitSpin);
    layout->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted) {
        m_defaultSaveFormat = formatCombo->currentText();
        m_maxUndoSteps = undoLimitSpin->value();
        saveSettings();
        statusBar()->showMessage(QStringLiteral("已儲存偏好設定"), 2000);
    }
}

void MainWindow::onOpenTutorialDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("使用教學"));
    dlg.resize(520, 360);

    auto *layout = new QVBoxLayout(&dlg);
    auto *tabs = new QTabWidget(&dlg);

    auto *guideBrowser = new QTextBrowser(tabs);
    guideBrowser->setHtml(QStringLiteral(
        "<h3>快速上手步驟</h3>"
        "<ol>"
        "<li><b>新增／開啟影像</b>：開啟 PNG / JPG / BMP 圖片或建立空白畫布，系統會永久保留原始影像。</li>"
        "<li><b>幾何轉換與透明度</b>：在左側面板可旋轉 90°/180°、進行 30° 轉 60° 任意角度旋轉、放大縮小、調整透明度與框選裁減。</li>"
        "<li><b>更改顏色與像素</b>：在右側面板可調整亮度、對比、色相／飽和度、套用濾鏡改色，或點擊畫布修改單點像素。</li>"
        "<li><b>復原／重設與存檔</b>：隨時可復原或一鍵重設回原圖，完成後儲存或另存新檔。</li>"
        "</ol>"
        ));

    auto *shortcutBrowser = new QTextBrowser(tabs);
    shortcutBrowser->setHtml(QStringLiteral(
        "<h3>常用快捷鍵</h3>"
        "<ul>"
        "<li><b>Ctrl+N</b>：新增空白影像</li>"
        "<li><b>Ctrl+O</b>：開啟影像</li>"
        "<li><b>Ctrl+S</b>：儲存影像</li>"
        "<li><b>Ctrl+Z</b>：復原上一步</li>"
        "<li><b>F1</b>：開啟使用教學</li>"
        "</ul>"
        ));

    tabs->addTab(guideBrowser, QStringLiteral("操作流程"));
    tabs->addTab(shortcutBrowser, QStringLiteral("快捷鍵"));

    auto *closeBtn = new QPushButton(QStringLiteral("關閉"), &dlg);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    layout->addWidget(tabs);
    layout->addWidget(closeBtn);
    dlg.exec();
}

void MainWindow::onOpenDesignSummaryDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("(2) AI 設計摘要"));
    dlg.resize(640, 440);

    auto *layout = new QVBoxLayout(&dlg);
    auto *tabs = new QTabWidget(&dlg);

    auto *flowBrowser = new QTextBrowser(tabs);
    flowBrowser->setHtml(QStringLiteral(
        "<h3>端到端串聯流程圖</h3>"
        "<pre>"
        "[按鈕 / 旋鈕 / 滑桿 / 選單 / 畫布互動]\n"
        "        │  (發出 clicked / valueChanged / triggered 訊號)\n"
        "        ▼\n"
        "[MainWindow 槽函式 (Slots)]\n"
        "        │  (檢核影像與參數、鎖定預覽基準圖、維護 Undo 與原圖保留)\n"
        "        ▼\n"
        "[類別分工層]\n"
        "  ├── MainWindow      ：UI 介面、控制項狀態、預覽協調、Undo/Reset、存檔與另存\n"
        "  └── ImageTransform  ：幾何轉換（旋轉/鏡像/30°~60°/縮放/裁減）、透明度與改色\n"
        "        │  (回傳新 QImage，m_originalImage 永不變更)\n"
        "        ▼\n"
        "[預覽與畫布顯示]\n"
        "  ├── 即時預覽：QImage -> QPixmap -> m_canvasLabel / m_scrollArea（更新尺寸與狀態列）\n"
        "  └── 套用確認：寫入 m_currentImage、推入 m_undoStack、標記 m_isModified\n"
        "        │\n"
        "        ▼\n"
        "[另存新檔]\n"
        "  └── onSaveImageAs()：依格式／副檔名將目前結果寫出至檔案"
        "</pre>"
        ));

    auto *bulletBrowser = new QTextBrowser(tabs);
    bulletBrowser->setHtml(QStringLiteral(
        "<h3>簡短條列摘要</h3>"
        "<ul>"
        "<li><b>類別分工：</b><code>MainWindow</code> 負責視窗介面、控制項互動、預覽管理、復原／重設與存檔；<code>ImageTransform</code> 專責幾何轉換、透明度與改色運算，並保持 <code>m_originalImage</code> 不變。</li>"
        "<li><b>按鈕／旋鈕與槽函式：</b>按鈕、滑桿、旋鈕／微調框（SpinBox）與選單動作觸發對應槽函式，完成參數同步、邊界防呆與狀態更新。</li>"
        "<li><b>幾何轉換：</b>透過 <code>ImageTransform</code> 執行 90°/180°/鏡像、30° 轉 60° 等任意角度旋轉、縮放與矩形裁減，更新影像與畫布尺寸。</li>"
        "<li><b>預覽：</b>滑桿或旋鈕變動時以操作前基準圖計算預覽並刷新畫布，避免重複運算失真；確認套用後再推入復原堆疊。</li>"
        "<li><b>另存：</b>透過另存新檔流程（支援 PNG / JPG / BMP 與預設格式補全）將編輯結果輸出為新檔案，保留原始影像與來源檔。</li>"
        "</ul>"
        ));

    tabs->addTab(flowBrowser, QStringLiteral("流程圖"));
    tabs->addTab(bulletBrowser, QStringLiteral("條列摘要"));

    auto *closeBtn = new QPushButton(QStringLiteral("關閉"), &dlg);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    layout->addWidget(tabs);
    layout->addWidget(closeBtn);
    dlg.exec();
}

void MainWindow::updateActionStates() {
    const bool hasImage = !m_currentImage.isNull();
    const bool hasPendingPreview = m_isAdjustingColor || m_isAdjustingRotate ||
                                   m_isAdjustingScale || m_isAdjustingOpacity;
    m_saveAct->setEnabled(hasImage);
    m_saveAsAct->setEnabled(hasImage);
    m_resetAct->setEnabled(hasImage && !m_originalImage.isNull());
    m_undoAct->setEnabled(hasImage && (hasPendingPreview || !m_undoStack.isEmpty()));

    m_rotateCwAct->setEnabled(hasImage);
    m_rotateCcwAct->setEnabled(hasImage);
    m_flipHAct->setEnabled(hasImage);
    m_flipVAct->setEnabled(hasImage);
    m_histogramAct->setEnabled(hasImage && !m_originalImage.isNull());
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_canvasLabel && !m_currentImage.isNull()) {
        if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(event);
            updateStatusPixelInfo(me->pos());

            if (m_isDraggingCrop && m_cropOverlayCheck && m_cropOverlayCheck->isChecked()) {
                const int x2 = std::clamp(me->pos().x(), 0, m_currentImage.width() - 1);
                const int y2 = std::clamp(me->pos().y(), 0, m_currentImage.height() - 1);
                const QRect rect = QRect(m_cropDragStart, QPoint(x2, y2)).normalized();

                m_cropXSpin->blockSignals(true);
                m_cropYSpin->blockSignals(true);
                m_cropWSpin->blockSignals(true);
                m_cropHSpin->blockSignals(true);
                m_cropXSpin->setValue(rect.x());
                m_cropYSpin->setValue(rect.y());
                m_cropWSpin->setValue(std::max(1, rect.width()));
                m_cropHSpin->setValue(std::max(1, rect.height()));
                m_cropXSpin->blockSignals(false);
                m_cropYSpin->blockSignals(false);
                m_cropWSpin->blockSignals(false);
                m_cropHSpin->blockSignals(false);

                refreshCanvasDisplay();
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                updateStatusPixelInfo(me->pos());
                const int x = std::clamp(me->pos().x(), 0, m_currentImage.width() - 1);
                const int y = std::clamp(me->pos().y(), 0, m_currentImage.height() - 1);

                m_pixelXSpin->setValue(x);
                m_pixelYSpin->setValue(y);
                const QRgb px = m_currentImage.pixel(x, y);
                m_pixelRSpin->setValue(qRed(px));
                m_pixelGSpin->setValue(qGreen(px));
                m_pixelBSpin->setValue(qBlue(px));

                if (m_cropOverlayCheck && m_cropOverlayCheck->isChecked()) {
                    m_isDraggingCrop = true;
                    m_cropDragStart = QPoint(x, y);
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton && m_isDraggingCrop) {
                m_isDraggingCrop = false;
                refreshCanvasDisplay();
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::updateStatusPixelInfo(const QPoint &widgetPos) {
    if (m_currentImage.isNull()) {
        return;
    }
    const int x = widgetPos.x();
    const int y = widgetPos.y();
    if (x >= 0 && x < m_currentImage.width() && y >= 0 && y < m_currentImage.height()) {
        const QRgb px = m_currentImage.pixel(x, y);
        const bool isZh = (m_language == QStringLiteral("zh_TW"));
        m_statusPixelLabel->setText(
            (isZh ? QStringLiteral("座標: (%1, %2) | RGBA: (%3, %4, %5, %6)")
                  : QStringLiteral("Pos: (%1, %2) | RGBA: (%3, %4, %5, %6)"))
                .arg(x).arg(y)
                .arg(qRed(px)).arg(qGreen(px)).arg(qBlue(px)).arg(qAlpha(px))
            );
    }
}