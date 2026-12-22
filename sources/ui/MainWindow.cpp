#include "ui/MainWindow.h"
#include "ui/NeonTheme.h"

#include <QAbstractItemView>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QScrollArea>
#include <QShortcut>
#include <QSplitter>
#include <QVBoxLayout>
#include <algorithm>

namespace {

void configureNeonTable(QTableWidget* table, const QStringList& headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setShowGrid(true);
}

QTableWidgetItem* makeItem(const QString& text,
                           Qt::Alignment align = Qt::AlignVCenter | Qt::AlignLeft,
                           const QColor& fg = QColor(),
                           bool mono = false,
                           bool bold = false) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(align);
    if (fg.isValid()) {
        item->setForeground(fg);
    }
    if (mono || bold) {
        QFont f(mono ? "JetBrains Mono" : "Segoe UI", mono ? 9 : 10, bold ? QFont::Bold : QFont::Normal);
        item->setFont(f);
    }
    return item;
}

void clearLayout(QLayout* layout) {
    if (!layout) return;
    while (QLayoutItem* item = layout->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
}

} // namespace

MainWindow::MainWindow(GuiAuthAdapter* authService, QWidget* parent)
    : QMainWindow(parent), authService_(authService) {
    setWindowTitle("PBL2 — EPFD-RAS (Neon Cyber-Fintech SOC)");
    resize(1440, 900);
    setMinimumSize(1280, 800);

    setupUi();
    retranslateUi();

    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshCustomersTable();
    refreshReviewQueueTable();
    refreshBlacklistTables();
    refreshMlDatasetPage();
    refreshMlPage();

    mlTrainProcess_ = new QProcess(this);
    connect(mlTrainProcess_, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        if (btnRetrainMl_) btnRetrainMl_->setEnabled(true);
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            state_.reloadMLAndDataset();
            refreshMlPage();
            refreshDashboardWidgets();
            if (lblMlTrainStatus_) {
                lblMlTrainStatus_->setText(
                    QString("Đã huấn luyện lại (%1) — bias=%2, thr=%3")
                        .arg(QDateTime::currentDateTime().toString("HH:mm:ss"))
                        .arg(state_.mlBias(), 0, 'f', 4)
                        .arg(state_.mlOptimalThreshold(), 0, 'f', 4));
                lblMlTrainStatus_->setStyleSheet("color: #00FF9D; font-size: 11px;");
            }
            if (!mlSilentTrain_) {
                QMessageBox::information(
                    this,
                    "ML Training Complete",
                    QString("Đã chạy train_model.py và cập nhật trọng số mới!\n"
                            "bias = %1\n"
                            "w_amount = %2, w_velocity = %3\n"
                            "w_distance = %4, w_device_risk = %5\n"
                            "optimal_threshold = %6")
                        .arg(state_.mlBias(), 0, 'f', 4)
                        .arg(state_.mlWeightAt(0), 0, 'f', 4)
                        .arg(state_.mlWeightAt(1), 0, 'f', 4)
                        .arg(state_.mlWeightAt(2), 0, 'f', 4)
                        .arg(state_.mlWeightAt(3), 0, 'f', 4)
                        .arg(state_.mlOptimalThreshold(), 0, 'f', 4));
            }
        } else {
            const QString errText = QString::fromUtf8(mlTrainProcess_->readAllStandardError()).trimmed();
            if (lblMlTrainStatus_) {
                lblMlTrainStatus_->setText(QString("Lỗi train_model.py (exit %1)").arg(exitCode));
                lblMlTrainStatus_->setStyleSheet("color: #FF4D6D; font-size: 11px;");
            }
            if (!mlSilentTrain_) {
                QMessageBox::warning(
                    this,
                    "ML Training Failed",
                    errText.isEmpty() ? QString("train_model.py thoát với mã %1.").arg(exitCode) : errText);
            }
        }
        mlSilentTrain_ = false;
        if (mlRetrainPending_) {
            mlRetrainPending_ = false;
            triggerTrainModel(true);
        }
    });

    csvWatcher_ = new QFileSystemWatcher(this);
    const QString csvPath = resolveEpfdDataPath("transactions.csv");
    if (QFile::exists(csvPath)) {
        csvWatcher_->addPath(csvPath);
    }
    connect(csvWatcher_, &QFileSystemWatcher::fileChanged, this, [this, csvPath](const QString&) {
        if (QFile::exists(csvPath) && !csvWatcher_->files().contains(csvPath)) {
            csvWatcher_->addPath(csvPath);
        }
        state_.reloadMLAndDataset();
        refreshMlPage();
        refreshDashboardWidgets();
        triggerTrainModel(true);
    });

    connect(&I18n::instance(), &I18n::languageChanged, this, &MainWindow::retranslateUi);

    // Phím tắt Ctrl + K chuyển nhanh vào ô tìm kiếm
    auto* searchShortcut = new QShortcut(QKeySequence("Ctrl+K"), this);
    connect(searchShortcut, &QShortcut::activated, this, [this]() {
        if (mainStack_->currentIndex() != 0) {
            navDashboard_->setChecked(true);
            mainStack_->setCurrentIndex(0);
        }
        txtSearch_->setFocus();
        txtSearch_->selectAll();
    });
}

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    rootLayout->addWidget(createTopHeader());

    auto* bodyLayout = new QHBoxLayout();
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    bodyLayout->addWidget(createSidebar());

    mainStack_ = new QStackedWidget(central);
    mainStack_->setObjectName("mainStack");
    mainStack_->addWidget(createDashboardPage());              // Index 0
    mainStack_->addWidget(createTransactionManagementPage());  // Index 1
    mainStack_->addWidget(createRiskEnginePage());             // Index 2
    mainStack_->addWidget(createBlacklistPage());              // Index 3
    mainStack_->addWidget(createMlDatasetPage());              // Index 4
    bodyLayout->addWidget(mainStack_, 1);

    rootLayout->addLayout(bodyLayout, 1);
    setCentralWidget(central);
}

// ============================================================================
// TOP HEADER (64px)
// ============================================================================
QWidget* MainWindow::createTopHeader() {
    auto* header = new QFrame(this);
    header->setObjectName("topHeader");
    header->setFixedHeight(64);

    auto* layout = new QHBoxLayout(header);
    layout->setContentsMargins(18, 0, 18, 0);
    layout->setSpacing(12);

    // Brand PBL2
    auto* lblBadge = new QLabel("P2", header);
    lblBadge->setObjectName("lblBrandBadge");
    lblBadge->setAlignment(Qt::AlignCenter);
    lblBadge->setFixedSize(36, 36);
    NeonTheme::applyNeonGlow(lblBadge, QColor(NeonTheme::NEON_CYAN), 14.0, 140);

    auto* brandCol = new QVBoxLayout();
    brandCol->setSpacing(0);
    brandCol->setContentsMargins(0, 0, 0, 0);
    auto* lblBrand = new QLabel("PBL2", header);
    lblBrand->setObjectName("lblBrand");
    NeonTheme::applyNeonGlow(lblBrand, QColor(NeonTheme::NEON_CYAN), 12.0, 100);
    lblAppSub_ = new QLabel(header);
    lblAppSub_->setProperty("role", "muted");
    brandCol->addWidget(lblBrand);
    brandCol->addWidget(lblAppSub_);

    layout->addWidget(lblBadge);
    layout->addLayout(brandCol);
    layout->addSpacing(20);

    // Search box + badge Ctrl + K
    auto* searchBox = new QFrame(header);
    searchBox->setObjectName("searchBox");
    searchBox->setFixedHeight(36);
    searchBox->setMinimumWidth(290);
    searchBox->setMaximumWidth(380);
    auto* searchLayout = new QHBoxLayout(searchBox);
    searchLayout->setContentsMargins(10, 0, 8, 0);
    searchLayout->setSpacing(6);

    txtSearch_ = new QLineEdit(searchBox);
    txtSearch_->setObjectName("txtSearch_");
    connect(txtSearch_, &QLineEdit::textChanged, this, &MainWindow::handleSearchChanged);

    auto* lblKbd = new QLabel("Ctrl + K", searchBox);
    lblKbd->setObjectName("lblKbd");
    searchLayout->addWidget(txtSearch_, 1);
    searchLayout->addWidget(lblKbd);
    layout->addWidget(searchBox, 1);

    layout->addStretch();

    // About button
    btnAbout_ = new QPushButton(header);
    btnAbout_->setObjectName("btnAbout");
    btnAbout_->setCursor(Qt::PointingHandCursor);
    connect(btnAbout_, &QPushButton::clicked, this, &MainWindow::showAboutDialog);
    layout->addWidget(btnAbout_);

    // Language toggle VI / EN
    btnLang_ = new QPushButton("VI / EN", header);
    btnLang_->setObjectName("btnLang");
    btnLang_->setCursor(Qt::PointingHandCursor);
    connect(btnLang_, &QPushButton::clicked, this, &MainWindow::handleLanguageToggle);
    layout->addWidget(btnLang_);

    // Notification Bell
    bellBtn_ = new QPushButton("🔔 3", header);
    bellBtn_->setObjectName("bellBtn");
    bellBtn_->setCursor(Qt::PointingHandCursor);
    connect(bellBtn_, &QPushButton::clicked, this, [this]() {
        navRiskEngine_->setChecked(true);
        mainStack_->setCurrentIndex(2);
    });
    layout->addWidget(bellBtn_);

    // Engine Ready Pill
    lblEngineStatus_ = new QLabel(header);
    lblEngineStatus_->setObjectName("lblEngineStatus");
    NeonTheme::applyNeonGlow(lblEngineStatus_, QColor(NeonTheme::NEON_EMERALD), 12.0, 95);
    layout->addWidget(lblEngineStatus_);

    // Admin Profile Menu
    btnAdminProfile_ = new QToolButton(header);
    btnAdminProfile_->setObjectName("btnAdminProfile");
    btnAdminProfile_->setPopupMode(QToolButton::InstantPopup);
    btnAdminProfile_->setCursor(Qt::PointingHandCursor);

    const QString user = authService_ ? authService_->getSessionUsername() : "admin";
    const QString role = authService_ ? authService_->getSessionRole() : "SOC Risk Administrator";
    btnAdminProfile_->setText(QString("👤 %1 ▾").arg(user));

    auto* menu = new QMenu(btnAdminProfile_);
    auto* actInfo = new QAction(QString("%1 — %2").arg(user, role), menu);
    actInfo->setEnabled(false);
    menu->addAction(actInfo);
    menu->addSeparator();
    actLogout_ = new QAction(TR("menu_logout"), menu);
    connect(actLogout_, &QAction::triggered, this, &MainWindow::logoutRequested);
    menu->addAction(actLogout_);
    btnAdminProfile_->setMenu(menu);
    layout->addWidget(btnAdminProfile_);

    return header;
}

// ============================================================================
// LEFT SIDEBAR (240px) — 5 Pages + 1 Demo Scenarios Dialog
// ============================================================================
QWidget* MainWindow::createSidebar() {
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(240);

    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(14, 18, 14, 18);
    layout->setSpacing(8);

    navGroup_ = new QButtonGroup(this);
    navGroup_->setExclusive(true);

    auto makeNav = [&](int index) -> QPushButton* {
        auto* btn = new QPushButton(sidebar);
        btn->setProperty("nav", true);
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        navGroup_->addButton(btn, index);
        layout->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, index]() {
            mainStack_->setCurrentIndex(index);
        });
        return btn;
    };

    navDashboard_  = makeNav(0);
    navCustomers_  = makeNav(1);
    navRiskEngine_ = makeNav(2);
    navBlacklist_  = makeNav(3);
    navMlData_     = makeNav(4);
    navDashboard_->setChecked(true);

    layout->addSpacing(8);
    auto* divider = new QFrame(sidebar);
    divider->setProperty("divider", true);
    layout->addWidget(divider);
    layout->addSpacing(8);

    // Mục 6: Mở hộp thoại Demo kịch bản
    navDemoBtn_ = new QPushButton(sidebar);
    navDemoBtn_->setObjectName("navDemoScenarios");
    navDemoBtn_->setCursor(Qt::PointingHandCursor);
    connect(navDemoBtn_, &QPushButton::clicked, this, &MainWindow::showDemoScenariosDialog);
    layout->addWidget(navDemoBtn_);

    layout->addStretch();

    // Footer thông tin phiên bản C++17 / Qt6
    auto* footerCard = new QFrame(sidebar);
    footerCard->setProperty("subcard", true);
    auto* fl = new QVBoxLayout(footerCard);
    fl->setContentsMargins(12, 10, 12, 10);
    fl->setSpacing(2);
    auto* lblVer = new QLabel("EPFD-RAS v1.0.0", footerCard);
    lblVer->setProperty("role", "mono");
    auto* lblStack = new QLabel("C++17 • Qt6 Widgets • 4 Rules", footerCard);
    lblStack->setProperty("role", "muted");
    fl->addWidget(lblVer);
    fl->addWidget(lblStack);
    layout->addWidget(footerCard);

    return sidebar;
}

// ============================================================================
// PAGE 0: DASHBOARD (Tổng quan)
// ============================================================================
QWidget* MainWindow::createDashboardPage() {
    auto* page = new QWidget(this);
    auto* outer = new QHBoxLayout(page);
    outer->setContentsMargins(16, 16, 16, 16);
    outer->setSpacing(16);

    // Cột chính bên trái (có scroll để mượt trên màn hình 1280x800)
    auto* scrollArea = new QScrollArea(page);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto* leftContainer = new QWidget();
    auto* leftCol = new QVBoxLayout(leftContainer);
    leftCol->setContentsMargins(0, 0, 4, 0);
    leftCol->setSpacing(14);

    // 1. Banner Quy trình 3 bước
    auto* banner = new QFrame(leftContainer);
    banner->setObjectName("pipelineBanner");
    auto* banLayout = new QHBoxLayout(banner);
    banLayout->setContentsMargins(14, 12, 14, 12);
    banLayout->setSpacing(10);

    auto makeStep = [&](QLabel*& titleOut, QLabel*& descOut, const QString& accentHex) -> QFrame* {
        auto* f = new QFrame(banner);
        f->setProperty("pipeStep", true);
        auto* vl = new QVBoxLayout(f);
        vl->setContentsMargins(12, 8, 12, 8);
        vl->setSpacing(3);
        titleOut = new QLabel(f);
        titleOut->setStyleSheet(QString("color: %1; font-weight: 700; font-size: 12px;").arg(accentHex));
        descOut = new QLabel(f);
        descOut->setProperty("role", "muted");
        descOut->setWordWrap(true);
        vl->addWidget(titleOut);
        vl->addWidget(descOut);
        return f;
    };

    auto* step1 = makeStep(lblPipe1Title_, lblPipe1Desc_, NeonTheme::NEON_CYAN);
    auto* step2 = makeStep(lblPipe2Title_, lblPipe2Desc_, NeonTheme::NEON_BLUE);

    auto* step3 = new QFrame(banner);
    step3->setProperty("pipeStep", true);
    auto* s3l = new QVBoxLayout(step3);
    s3l->setContentsMargins(12, 8, 12, 8);
    s3l->setSpacing(5);
    lblPipe3Title_ = new QLabel(step3);
    lblPipe3Title_->setStyleSheet("color: #00FF9D; font-weight: 700; font-size: 12px;");
    auto* pillRow = new QHBoxLayout();
    pillRow->setSpacing(5);
    auto addPill = [&](const QString& txt, const QString& badgeType) {
        auto* b = new QLabel(txt, step3);
        b->setProperty("badge", badgeType);
        pillRow->addWidget(b);
    };
    addPill("APPROVE", "approve");
    addPill("CHALLENGE", "challenge");
    addPill("REVIEW", "review");
    addPill("BLOCK", "block");
    pillRow->addStretch();
    s3l->addWidget(lblPipe3Title_);
    s3l->addLayout(pillRow);

    auto makeArrow = [&]() -> QLabel* {
        auto* a = new QLabel("→", banner);
        a->setStyleSheet("color: #00E5FF; font-size: 18px; font-weight: 800;");
        a->setAlignment(Qt::AlignCenter);
        return a;
    };

    banLayout->addWidget(step1, 1);
    banLayout->addWidget(makeArrow());
    banLayout->addWidget(step2, 1);
    banLayout->addWidget(makeArrow());
    banLayout->addWidget(step3, 1);
    leftCol->addWidget(banner);

    // 2. Hàng 4 thẻ KPI + SparklineWidget
    auto* kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(12);

    auto makeKpiCard = [&](const QString& objName, const QColor& color,
                           QLabel*& titleLbl, QLabel*& valLbl, SparklineWidget*& sparkOut) -> QFrame* {
        auto* card = new QFrame(leftContainer);
        card->setObjectName(objName);
        card->setMinimumHeight(96);
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(14, 12, 14, 10);
        vl->setSpacing(6);

        titleLbl = new QLabel(card);
        titleLbl->setProperty("role", "subtitle");
        vl->addWidget(titleLbl);

        auto* mid = new QHBoxLayout();
        mid->setSpacing(8);
        valLbl = new QLabel("0", card);
        valLbl->setProperty("kpiValue", true);
        valLbl->setStyleSheet(QString("color: %1;").arg(color.name()));

        sparkOut = new SparklineWidget(color, card);
        mid->addWidget(valLbl);
        mid->addWidget(sparkOut, 1);
        vl->addLayout(mid);
        return card;
    };

    kpiRow->addWidget(makeKpiCard("kpiCardTotal",   QColor(NeonTheme::NEON_CYAN),    lblKpiTotalTitle_,   lblKpiTotalVal_,   sparkTotal_), 1);
    kpiRow->addWidget(makeKpiCard("kpiCardApprove", QColor(NeonTheme::NEON_EMERALD), lblKpiApproveTitle_, lblKpiApproveVal_, sparkApprove_), 1);
    kpiRow->addWidget(makeKpiCard("kpiCardReview",  QColor(NeonTheme::NEON_AMBER),   lblKpiReviewTitle_,  lblKpiReviewVal_,  sparkReview_), 1);
    kpiRow->addWidget(makeKpiCard("kpiCardBlock",   QColor(NeonTheme::NEON_CRIMSON), lblKpiBlockTitle_,   lblKpiBlockVal_,   sparkBlock_), 1);
    leftCol->addLayout(kpiRow);

    sparkTotal_->setData({0, 0});
    sparkApprove_->setData({0, 0});
    sparkReview_->setData({0, 0});
    sparkBlock_->setData({0, 0});

    // 3. Hàng 2 biểu đồ (TrendChartWidget + DonutChartWidget)
    auto* chartsRow = new QHBoxLayout();
    chartsRow->setSpacing(12);

    // Trend Card
    auto* trendCard = new QFrame(leftContainer);
    trendCard->setProperty("card", true);
    trendCard->setMinimumHeight(248);
    auto* tcLayout = new QVBoxLayout(trendCard);
    tcLayout->setContentsMargins(14, 12, 14, 12);
    tcLayout->setSpacing(6);

    auto* trendHead = new QHBoxLayout();
    lblTrendTitle_ = new QLabel(trendCard);
    lblTrendTitle_->setProperty("role", "sectionTitle");
    btnLivePulse_ = new QPushButton(trendCard);
    btnLivePulse_->setCheckable(true);
    btnLivePulse_->setChecked(true);
    btnLivePulse_->setProperty("variant", "success");
    btnLivePulse_->setCursor(Qt::PointingHandCursor);
    connect(btnLivePulse_, &QPushButton::toggled, this, [this](bool on) {
        trendChart_->setLivePulseEnabled(on);
        btnLivePulse_->setText(on ? TR("pulse_on") : TR("pulse_off"));
        btnLivePulse_->setProperty("variant", on ? "success" : "ghost");
        btnLivePulse_->style()->unpolish(btnLivePulse_);
        btnLivePulse_->style()->polish(btnLivePulse_);
    });
    cmbDays_ = new QComboBox(trendCard);
    cmbDays_->setFixedWidth(182);
    connect(cmbDays_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::handleDaysFilterChanged);
    trendHead->addWidget(lblTrendTitle_);
    trendHead->addStretch();
    trendHead->addWidget(btnLivePulse_);
    trendHead->addWidget(cmbDays_);
    tcLayout->addLayout(trendHead);

    trendChart_ = new TrendChartWidget(trendCard);
    tcLayout->addWidget(trendChart_, 1);

    // Donut Card
    auto* donutCard = new QFrame(leftContainer);
    donutCard->setProperty("card", true);
    donutCard->setMinimumHeight(248);
    auto* dcLayout = new QVBoxLayout(donutCard);
    dcLayout->setContentsMargins(14, 12, 14, 12);
    dcLayout->setSpacing(8);

    lblDonutTitle_ = new QLabel(donutCard);
    lblDonutTitle_->setProperty("role", "sectionTitle");
    dcLayout->addWidget(lblDonutTitle_);

    auto* donutBody = new QHBoxLayout();
    donutBody->setSpacing(12);
    donutChart_ = new DonutChartWidget(donutCard);
    donutBody->addWidget(donutChart_, 0, Qt::AlignCenter);

    auto* legendCol = new QVBoxLayout();
    legendCol->setSpacing(10);
    legendCol->addStretch();
    lblLegendApprove_ = new QLabel(donutCard);
    lblLegendApprove_->setStyleSheet("color: #00FF9D; font-family: 'JetBrains Mono', Consolas; font-size: 12px; font-weight: 700;");
    lblLegendReview_ = new QLabel(donutCard);
    lblLegendReview_->setStyleSheet("color: #FFB800; font-family: 'JetBrains Mono', Consolas; font-size: 12px; font-weight: 700;");
    lblLegendBlock_ = new QLabel(donutCard);
    lblLegendBlock_->setStyleSheet("color: #FF3366; font-family: 'JetBrains Mono', Consolas; font-size: 12px; font-weight: 700;");
    legendCol->addWidget(lblLegendApprove_);
    legendCol->addWidget(lblLegendReview_);
    legendCol->addWidget(lblLegendBlock_);
    legendCol->addStretch();
    donutBody->addLayout(legendCol, 1);
    dcLayout->addLayout(donutBody, 1);

    chartsRow->addWidget(trendCard, 63);
    chartsRow->addWidget(donutCard, 37);
    leftCol->addLayout(chartsRow);

    // 4. Bảng Giao dịch gần đây (9 cột)
    auto* recentCard = new QFrame(leftContainer);
    recentCard->setProperty("card", true);
    auto* recLayout = new QVBoxLayout(recentCard);
    recLayout->setContentsMargins(14, 12, 14, 12);
    recLayout->setSpacing(8);

    auto* recHead = new QHBoxLayout();
    lblRecentTitle_ = new QLabel(recentCard);
    lblRecentTitle_->setProperty("role", "sectionTitle");
    lblRecentHint_ = new QLabel(recentCard);
    lblRecentHint_->setProperty("role", "muted");
    btnLiveStream_ = new QPushButton(recentCard);
    btnLiveStream_->setCheckable(true);
    btnLiveStream_->setChecked(false);
    btnLiveStream_->setProperty("variant", "ghost");
    btnLiveStream_->setCursor(Qt::PointingHandCursor);

    liveStreamTimer_ = new QTimer(this);
    liveStreamTimer_->setInterval(2600);
    connect(liveStreamTimer_, &QTimer::timeout, this, [this]() {
        static int step = 0;
        const int scenIds[] = {1, 1, 2, 1, 3, 1, 2};
        const int id = scenIds[step % 7];
        step++;
        state_.runDemoScenario(id);
        sparkTotal_->appendValue(state_.countTotalSample);
        sparkApprove_->appendValue(state_.countApproved);
        sparkReview_->appendValue(state_.countReview);
        sparkBlock_->appendValue(state_.countBlocked);
        refreshDashboardWidgets();
        refreshRecentTable();
        refreshPriorityAlerts();
        refreshReviewQueueTable();
    });
    connect(btnLiveStream_, &QPushButton::toggled, this, [this](bool on) {
        if (on) liveStreamTimer_->start();
        else liveStreamTimer_->stop();
        btnLiveStream_->setText(on ? TR("stream_on") : TR("stream_off"));
        btnLiveStream_->setProperty("variant", on ? "success" : "ghost");
        btnLiveStream_->style()->unpolish(btnLiveStream_);
        btnLiveStream_->style()->polish(btnLiveStream_);
    });

    recHead->addWidget(lblRecentTitle_);
    recHead->addSpacing(10);
    recHead->addWidget(lblRecentHint_);
    recHead->addStretch();
    recHead->addWidget(btnLiveStream_);
    recLayout->addLayout(recHead);

    tableRecent_ = new QTableWidget(recentCard);
    tableRecent_->setMinimumHeight(250);
    configureNeonTable(tableRecent_, {"#", "TX ID", "Time", "Amount", "Vel", "Device", "ML", "Score", "Decision"});
    tableRecent_->setColumnWidth(0, 36);
    tableRecent_->setColumnWidth(1, 152);
    tableRecent_->setColumnWidth(2, 82);
    tableRecent_->setColumnWidth(3, 96);
    tableRecent_->setColumnWidth(4, 86);
    tableRecent_->setColumnWidth(5, 96);
    tableRecent_->setColumnWidth(6, 78);
    tableRecent_->setColumnWidth(7, 94);
    connect(tableRecent_, &QTableWidget::cellClicked, this, &MainWindow::handleRecentTableClicked);
    recLayout->addWidget(tableRecent_);

    recentEmptyBox_ = new QFrame(recentCard);
    recentEmptyBox_->setProperty("subcard", true);
    auto* emptyL = new QHBoxLayout(recentEmptyBox_);
    emptyL->setContentsMargins(16, 14, 16, 14);
    lblRecentEmpty_ = new QLabel(recentEmptyBox_);
    lblRecentEmpty_->setProperty("role", "subtitle");
    btnClearFilter_ = new QPushButton(recentEmptyBox_);
    btnClearFilter_->setProperty("variant", "ghost");
    btnClearFilter_->setCursor(Qt::PointingHandCursor);
    connect(btnClearFilter_, &QPushButton::clicked, this, [this]() { txtSearch_->clear(); });
    emptyL->addWidget(lblRecentEmpty_, 1);
    emptyL->addWidget(btnClearFilter_);
    recentEmptyBox_->setVisible(false);
    recLayout->addWidget(recentEmptyBox_);

    leftCol->addWidget(recentCard);

    // 5. Thanh kích hoạt 3 Kịch bản Demo nhanh
    leftCol->addWidget(createBottomScenarioBar());

    scrollArea->setWidget(leftContainer);
    outer->addWidget(scrollArea, 1);
    outer->addWidget(createRightPanel());
    return page;
}

QWidget* MainWindow::createBottomScenarioBar() {
    auto* card = new QFrame(this);
    card->setProperty("card", true);
    auto* vl = new QVBoxLayout(card);
    vl->setContentsMargins(14, 10, 14, 12);
    vl->setSpacing(8);

    lblScenTitle_ = new QLabel(card);
    lblScenTitle_->setProperty("role", "sectionTitle");
    vl->addWidget(lblScenTitle_);

    auto* row = new QHBoxLayout();
    row->setSpacing(10);

    btnScen1_ = new QPushButton(card);
    btnScen1_->setObjectName("btnScenarioNormal");
    btnScen1_->setCursor(Qt::PointingHandCursor);
    connect(btnScen1_, &QPushButton::clicked, this, [this]() { handleRunDemoScenario(1); });

    btnScen2_ = new QPushButton(card);
    btnScen2_->setObjectName("btnScenarioVelocity");
    btnScen2_->setCursor(Qt::PointingHandCursor);
    connect(btnScen2_, &QPushButton::clicked, this, [this]() { handleRunDemoScenario(2); });

    btnScen3_ = new QPushButton(card);
    btnScen3_->setObjectName("btnScenarioHighAmount");
    btnScen3_->setCursor(Qt::PointingHandCursor);
    connect(btnScen3_, &QPushButton::clicked, this, [this]() { handleRunDemoScenario(3); });

    btnCustomTx_ = new QPushButton(card);
    btnCustomTx_->setProperty("variant", "primary");
    btnCustomTx_->setCursor(Qt::PointingHandCursor);
    connect(btnCustomTx_, &QPushButton::clicked, this, &MainWindow::showCustomTxDialog);

    row->addWidget(btnScen1_, 1);
    row->addWidget(btnScen2_, 1);
    row->addWidget(btnScen3_, 1);
    row->addWidget(btnCustomTx_, 1);
    vl->addLayout(row);
    return card;
}

// ============================================================================
// RIGHT PANEL (340px): Cảnh báo ưu tiên, 4 Bộ luật đang bật, Trình dự báo ML
// ============================================================================
QWidget* MainWindow::createRightPanel() {
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFixedWidth(342);

    auto* panel = new QWidget();
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 2, 0);
    layout->setSpacing(12);

    // 1. Cảnh báo ưu tiên
    auto* alertsCard = new QFrame(panel);
    alertsCard->setProperty("card", true);
    auto* al = new QVBoxLayout(alertsCard);
    al->setContentsMargins(14, 12, 14, 12);
    al->setSpacing(8);

    auto* aHead = new QHBoxLayout();
    lblAlertsTitle_ = new QLabel(alertsCard);
    lblAlertsTitle_->setProperty("role", "sectionTitle");
    btnViewAllAlerts_ = new QPushButton(alertsCard);
    btnViewAllAlerts_->setProperty("variant", "ghost");
    btnViewAllAlerts_->setCursor(Qt::PointingHandCursor);
    connect(btnViewAllAlerts_, &QPushButton::clicked, this, [this]() {
        navRiskEngine_->setChecked(true);
        mainStack_->setCurrentIndex(2);
    });
    aHead->addWidget(lblAlertsTitle_);
    aHead->addStretch();
    aHead->addWidget(btnViewAllAlerts_);
    al->addLayout(aHead);

    alertsListLayout_ = new QVBoxLayout();
    alertsListLayout_->setSpacing(8);
    al->addLayout(alertsListLayout_);
    layout->addWidget(alertsCard);

    // 2. Bộ luật đang bật (Đúng 4 luật thực tế)
    auto* rulesCard = new QFrame(panel);
    rulesCard->setProperty("card", true);
    auto* rl = new QVBoxLayout(rulesCard);
    rl->setContentsMargins(14, 12, 14, 12);
    rl->setSpacing(8);

    lblRulesTitle_ = new QLabel(rulesCard);
    lblRulesTitle_->setProperty("role", "sectionTitle");
    rl->addWidget(lblRulesTitle_);

    ruleDescLabels_.clear();
    for (const auto& rule : state_.rules) {
        auto* rowFrame = new QFrame(rulesCard);
        rowFrame->setProperty("subcard", true);
        auto* rowL = new QHBoxLayout(rowFrame);
        rowL->setContentsMargins(10, 8, 10, 8);
        rowL->setSpacing(8);

        auto* infoCol = new QVBoxLayout();
        infoCol->setSpacing(2);
        auto* lblName = new QLabel(rule.displayName, rowFrame);
        lblName->setStyleSheet("color: #F1F5F9; font-weight: 700; font-size: 12px;");
        auto* lblDesc = new QLabel(rule.descVi, rowFrame);
        lblDesc->setProperty("role", "muted");
        lblDesc->setWordWrap(true);
        ruleDescLabels_.push_back(lblDesc);
        infoCol->addWidget(lblName);
        infoCol->addWidget(lblDesc);

        auto* sw = new NeonToggleSwitch(rule.enabled, rowFrame);
        const QString key = rule.ruleKey;
        connect(sw, &QAbstractButton::toggled, this, [this, key](bool checked) {
            handleRuleToggled(key, checked);
        });

        rowL->addLayout(infoCol, 1);
        rowL->addWidget(sw, 0, Qt::AlignVCenter);
        rl->addWidget(rowFrame);
    }
    layout->addWidget(rulesCard);

    // 3. Trình dự báo ML (NativeMLPredictor)
    auto* mlCard = new QFrame(panel);
    mlCard->setProperty("card", true);
    auto* mll = new QVBoxLayout(mlCard);
    mll->setContentsMargins(14, 12, 14, 12);
    mll->setSpacing(8);

    lblMlPanelTitle_ = new QLabel(mlCard);
    lblMlPanelTitle_->setProperty("role", "sectionTitle");
    mll->addWidget(lblMlPanelTitle_);

    lblMlLoadedBadge_ = new QLabel(mlCard);
    lblMlLoadedBadge_->setProperty("badge", "approve");
    mll->addWidget(lblMlLoadedBadge_, 0, Qt::AlignLeft);

    auto* chipsGrid = new QGridLayout();
    chipsGrid->setSpacing(6);
    const QStringList tags = {"amount", "velocity", "distance", "device_risk"};
    for (int i = 0; i < tags.size(); ++i) {
        auto* chip = new QLabel(tags[i], mlCard);
        chip->setProperty("badge", "feature");
        chip->setAlignment(Qt::AlignCenter);
        chipsGrid->addWidget(chip, i / 2, i % 2);
    }
    mll->addLayout(chipsGrid);

    auto* formulaBox = new QFrame(mlCard);
    formulaBox->setObjectName("formulaBox");
    auto* fbl = new QVBoxLayout(formulaBox);
    fbl->setContentsMargins(10, 8, 10, 8);
    fbl->setSpacing(2);
    auto* f1 = new QLabel("z = bias + Σ(w_i · x_i)", formulaBox);
    f1->setProperty("role", "mono");
    auto* f2 = new QLabel("P(fraud) = 1 / (1 + exp(-z))", formulaBox);
    f2->setStyleSheet("color: #00FF9D; font-family: 'JetBrains Mono', Consolas; font-size: 11px;");
    fbl->addWidget(f1);
    fbl->addWidget(f2);
    mll->addWidget(formulaBox);

    layout->addWidget(mlCard);
    layout->addStretch();

    scroll->setWidget(panel);
    return scroll;
}

// ============================================================================
// PAGE 1: GIAO DỊCH, KHÁCH HÀNG & TÀI KHOẢN (CustomerDAL & AccountDAL)
// ============================================================================
QWidget* MainWindow::createTransactionManagementPage() {
    auto* page = new QWidget(this);
    auto* vl = new QVBoxLayout(page);
    vl->setContentsMargins(18, 16, 18, 16);
    vl->setSpacing(12);

    lblP1Title_ = new QLabel(page);
    lblP1Title_->setProperty("role", "pageTitle");
    vl->addWidget(lblP1Title_);

    auto* splitter = new QSplitter(Qt::Vertical, page);

    // Khối trên: Khách hàng
    auto* custCard = new QFrame(splitter);
    custCard->setProperty("card", true);
    auto* cl = new QVBoxLayout(custCard);
    cl->setContentsMargins(14, 12, 14, 12);
    cl->setSpacing(10);

    auto* custBar = new QHBoxLayout();
    lblP1CustHeader_ = new QLabel(custCard);
    lblP1CustHeader_->setProperty("role", "sectionTitle");
    custBar->addWidget(lblP1CustHeader_);
    custBar->addStretch();

    btnAddCust_ = new QPushButton(custCard);
    btnAddCust_->setProperty("variant", "primary");
    btnAddCust_->setCursor(Qt::PointingHandCursor);
    connect(btnAddCust_, &QPushButton::clicked, this, &MainWindow::handleAddCustomer);

    btnOpenAcct_ = new QPushButton(custCard);
    btnOpenAcct_->setCursor(Qt::PointingHandCursor);
    connect(btnOpenAcct_, &QPushButton::clicked, this, &MainWindow::handleOpenAccount);

    btnToggleKyc_ = new QPushButton(custCard);
    btnToggleKyc_->setProperty("variant", "success");
    btnToggleKyc_->setCursor(Qt::PointingHandCursor);
    connect(btnToggleKyc_, &QPushButton::clicked, this, &MainWindow::handleToggleKyc);

    btnChangeTier_ = new QPushButton(custCard);
    btnChangeTier_->setProperty("variant", "warning");
    btnChangeTier_->setCursor(Qt::PointingHandCursor);
    connect(btnChangeTier_, &QPushButton::clicked, this, &MainWindow::handleChangeRiskTier);

    custBar->addWidget(btnAddCust_);
    custBar->addWidget(btnOpenAcct_);
    custBar->addWidget(btnToggleKyc_);
    custBar->addWidget(btnChangeTier_);
    cl->addLayout(custBar);

    tableCustomers_ = new QTableWidget(custCard);
    configureNeonTable(tableCustomers_, {"ID", "Name", "Email", "Phone", "City", "Risk Tier", "KYC", "Accounts"});
    connect(tableCustomers_, &QTableWidget::itemSelectionChanged, this, &MainWindow::handleCustomerSelected);
    cl->addWidget(tableCustomers_, 1);

    // Khối dưới: Tài khoản liên kết
    auto* acctCard = new QFrame(splitter);
    acctCard->setProperty("card", true);
    auto* acl = new QVBoxLayout(acctCard);
    acl->setContentsMargins(14, 12, 14, 12);
    acl->setSpacing(10);

    auto* acctBar = new QHBoxLayout();
    lblP1AcctHeader_ = new QLabel(acctCard);
    lblP1AcctHeader_->setProperty("role", "sectionTitle");
    acctBar->addWidget(lblP1AcctHeader_);
    acctBar->addStretch();

    btnDeposit_ = new QPushButton(acctCard);
    btnDeposit_->setProperty("variant", "success");
    btnDeposit_->setCursor(Qt::PointingHandCursor);
    connect(btnDeposit_, &QPushButton::clicked, this, &MainWindow::handleAccountDeposit);

    btnWithdraw_ = new QPushButton(acctCard);
    btnWithdraw_->setCursor(Qt::PointingHandCursor);
    connect(btnWithdraw_, &QPushButton::clicked, this, &MainWindow::handleAccountWithdraw);

    btnFreeze_ = new QPushButton(acctCard);
    btnFreeze_->setProperty("variant", "danger");
    btnFreeze_->setCursor(Qt::PointingHandCursor);
    connect(btnFreeze_, &QPushButton::clicked, this, &MainWindow::handleAccountFreeze);

    btnUnfreeze_ = new QPushButton(acctCard);
    btnUnfreeze_->setProperty("variant", "warning");
    btnUnfreeze_->setCursor(Qt::PointingHandCursor);
    connect(btnUnfreeze_, &QPushButton::clicked, this, &MainWindow::handleAccountUnfreeze);

    acctBar->addWidget(btnDeposit_);
    acctBar->addWidget(btnWithdraw_);
    acctBar->addWidget(btnFreeze_);
    acctBar->addWidget(btnUnfreeze_);
    acl->addLayout(acctBar);

    tableCustomerLinkedAccounts_ = new QTableWidget(acctCard);
    configureNeonTable(tableCustomerLinkedAccounts_, {"Account ID", "Balance", "Currency", "Status"});
    acl->addWidget(tableCustomerLinkedAccounts_, 1);

    splitter->addWidget(custCard);
    splitter->addWidget(acctCard);
    splitter->setStretchFactor(0, 6);
    splitter->setStretchFactor(1, 4);

    vl->addWidget(splitter, 1);
    return page;
}

// ============================================================================
// PAGE 2: ĐỘNG CƠ RỦI RO & HÀNG ĐỢI ƯU TIÊN (PriorityQueue<RiskAssessment>)
// ============================================================================
QWidget* MainWindow::createRiskEnginePage() {
    auto* page = new QWidget(this);
    auto* vl = new QVBoxLayout(page);
    vl->setContentsMargins(18, 16, 18, 16);
    vl->setSpacing(12);

    auto* topRow = new QHBoxLayout();
    auto* titleCol = new QVBoxLayout();
    titleCol->setSpacing(2);
    lblP2Title_ = new QLabel(page);
    lblP2Title_->setProperty("role", "pageTitle");
    lblP2Sub_ = new QLabel(page);
    lblP2Sub_->setProperty("role", "subtitle");
    titleCol->addWidget(lblP2Title_);
    titleCol->addWidget(lblP2Sub_);
    topRow->addLayout(titleCol);

    lblQueueCount_ = new QLabel("0", page);
    lblQueueCount_->setProperty("badge", "review");
    topRow->addWidget(lblQueueCount_, 0, Qt::AlignVCenter);
    topRow->addStretch();

    btnOverrideOk_ = new QPushButton(page);
    btnOverrideOk_->setProperty("variant", "success");
    btnOverrideOk_->setCursor(Qt::PointingHandCursor);
    connect(btnOverrideOk_, &QPushButton::clicked, this, &MainWindow::handleReviewQueueApprove);

    btnConfirmFraud_ = new QPushButton(page);
    btnConfirmFraud_->setProperty("variant", "danger");
    btnConfirmFraud_->setCursor(Qt::PointingHandCursor);
    connect(btnConfirmFraud_, &QPushButton::clicked, this, &MainWindow::handleReviewQueueConfirmFraud);

    btnRefreshQueue_ = new QPushButton(page);
    btnRefreshQueue_->setCursor(Qt::PointingHandCursor);
    connect(btnRefreshQueue_, &QPushButton::clicked, this, &MainWindow::refreshReviewQueueTable);

    topRow->addWidget(btnOverrideOk_);
    topRow->addWidget(btnConfirmFraud_);
    topRow->addWidget(btnRefreshQueue_);
    vl->addLayout(topRow);

    auto* splitter = new QSplitter(Qt::Vertical, page);

    auto* tableCard = new QFrame(splitter);
    tableCard->setProperty("card", true);
    auto* tl = new QVBoxLayout(tableCard);
    tl->setContentsMargins(14, 12, 14, 12);
    tableReviewQueue_ = new QTableWidget(tableCard);
    configureNeonTable(tableReviewQueue_, {"TX ID", "Customer", "Amount", "Risk Score", "Reason", "Action"});
    connect(tableReviewQueue_, &QTableWidget::itemSelectionChanged, this, &MainWindow::handleReviewRowSelected);
    tl->addWidget(tableReviewQueue_);

    auto* detailCard = new QFrame(splitter);
    detailCard->setProperty("card", true);
    auto* dl = new QVBoxLayout(detailCard);
    dl->setContentsMargins(14, 12, 14, 12);
    dl->setSpacing(8);
    lblP2DetailTitle_ = new QLabel(detailCard);
    lblP2DetailTitle_->setProperty("role", "sectionTitle");
    dl->addWidget(lblP2DetailTitle_);

    auto* detailBody = new QHBoxLayout();
    detailBody->setSpacing(14);

    auto* visualBox = new QFrame(detailCard);
    visualBox->setProperty("subcard", true);
    visualBox->setFixedWidth(280);
    auto* vbl = new QVBoxLayout(visualBox);
    vbl->setContentsMargins(12, 10, 12, 10);
    vbl->setSpacing(8);

    reviewGauge_ = new RiskGaugeWidget(visualBox);
    barRuleScore_ = new NeonScoreBar("Rule Score (50%)", QColor(NeonTheme::NEON_CYAN), visualBox);
    barMlScore_ = new NeonScoreBar("ML Score (40%)", QColor(NeonTheme::NEON_AMBER), visualBox);
    barProfileScore_ = new NeonScoreBar("Profile Score (10%)", QColor(NeonTheme::NEON_EMERALD), visualBox);
    vbl->addWidget(reviewGauge_, 0, Qt::AlignHCenter);
    vbl->addWidget(barRuleScore_);
    vbl->addWidget(barMlScore_);
    vbl->addWidget(barProfileScore_);

    txtReviewDetail_ = new QTextEdit(detailCard);
    txtReviewDetail_->setObjectName("txtReviewDetail_");
    txtReviewDetail_->setReadOnly(true);
    detailBody->addWidget(visualBox);
    detailBody->addWidget(txtReviewDetail_, 1);
    dl->addLayout(detailBody, 1);

    splitter->addWidget(tableCard);
    splitter->addWidget(detailCard);
    splitter->setStretchFactor(0, 65);
    splitter->setStretchFactor(1, 35);
    vl->addWidget(splitter, 1);

    return page;
}

// ============================================================================
// PAGE 3: QUẢN LÝ DANH SÁCH ĐEN (BlacklistRule & data/blacklist.txt)
// ============================================================================
QWidget* MainWindow::createBlacklistPage() {
    auto* page = new QWidget(this);
    auto* vl = new QVBoxLayout(page);
    vl->setContentsMargins(18, 16, 18, 16);
    vl->setSpacing(14);

    lblP3Title_ = new QLabel(page);
    lblP3Title_->setProperty("role", "pageTitle");
    lblP3Sub_ = new QLabel(page);
    lblP3Sub_->setProperty("role", "subtitle");
    vl->addWidget(lblP3Title_);
    vl->addWidget(lblP3Sub_);

    // Form thêm mới
    auto* formCard = new QFrame(page);
    formCard->setProperty("card", true);
    auto* fl = new QHBoxLayout(formCard);
    fl->setContentsMargins(14, 12, 14, 12);
    fl->setSpacing(10);

    cmbBlacklistType_ = new QComboBox(formCard);
    cmbBlacklistType_->setMinimumWidth(210);
    txtBlacklistValue_ = new QLineEdit(formCard);
    txtBlacklistValue_->setStyleSheet("font-family: 'JetBrains Mono', Consolas;");
    btnAddBlacklist_ = new QPushButton(formCard);
    btnAddBlacklist_->setProperty("variant", "danger");
    btnAddBlacklist_->setCursor(Qt::PointingHandCursor);
    connect(btnAddBlacklist_, &QPushButton::clicked, this, &MainWindow::handleAddBlacklistEntry);
    connect(txtBlacklistValue_, &QLineEdit::returnPressed, this, &MainWindow::handleAddBlacklistEntry);

    btnRemoveBlacklist_ = new QPushButton(formCard);
    btnRemoveBlacklist_->setCursor(Qt::PointingHandCursor);
    connect(btnRemoveBlacklist_, &QPushButton::clicked, this, &MainWindow::handleRemoveBlacklistEntry);

    fl->addWidget(cmbBlacklistType_);
    fl->addWidget(txtBlacklistValue_, 1);
    fl->addWidget(btnAddBlacklist_);
    fl->addWidget(btnRemoveBlacklist_);
    vl->addWidget(formCard);

    // 3 Bảng song song: IP Address, Card Number & Account ID
    auto* tablesRow = new QHBoxLayout();
    tablesRow->setSpacing(12);

    auto* ipCard = new QFrame(page);
    ipCard->setProperty("card", true);
    auto* ipl = new QVBoxLayout(ipCard);
    ipl->setContentsMargins(12, 10, 12, 10);
    ipl->setSpacing(6);
    lblBlIpHeader_ = new QLabel(ipCard);
    lblBlIpHeader_->setProperty("role", "sectionTitle");
    tableBlacklistIp_ = new QTableWidget(ipCard);
    configureNeonTable(tableBlacklistIp_, {"IP Address", "Status"});
    ipl->addWidget(lblBlIpHeader_);
    ipl->addWidget(tableBlacklistIp_, 1);

    auto* cardPanel = new QFrame(page);
    cardPanel->setProperty("card", true);
    auto* cpl = new QVBoxLayout(cardPanel);
    cpl->setContentsMargins(12, 10, 12, 10);
    cpl->setSpacing(6);
    lblBlCardHeader_ = new QLabel(cardPanel);
    lblBlCardHeader_->setProperty("role", "sectionTitle");
    tableBlacklistCard_ = new QTableWidget(cardPanel);
    configureNeonTable(tableBlacklistCard_, {"Card Number", "Status"});
    cpl->addWidget(lblBlCardHeader_);
    cpl->addWidget(tableBlacklistCard_, 1);

    auto* accPanel = new QFrame(page);
    accPanel->setProperty("card", true);
    auto* apl = new QVBoxLayout(accPanel);
    apl->setContentsMargins(12, 10, 12, 10);
    apl->setSpacing(6);
    lblBlAccHeader_ = new QLabel(accPanel);
    lblBlAccHeader_->setProperty("role", "sectionTitle");
    tableBlacklistAcc_ = new QTableWidget(accPanel);
    configureNeonTable(tableBlacklistAcc_, {"Account ID", "Status"});
    apl->addWidget(lblBlAccHeader_);
    apl->addWidget(tableBlacklistAcc_, 1);

    tablesRow->addWidget(ipCard, 1);
    tablesRow->addWidget(cardPanel, 1);
    tablesRow->addWidget(accPanel, 1);
    vl->addLayout(tablesRow, 1);

    // Cấu hình ngưỡng Rules & RiskPolicy chia thành 3 nhóm trực quan
    auto* policyRow = new QHBoxLayout();
    policyRow->setSpacing(12);

    auto makePolicyGroup = [&](QLabel*& titleLbl) -> std::pair<QFrame*, QHBoxLayout*> {
        auto* card = new QFrame(page);
        card->setProperty("card", true);
        auto* vlGroup = new QVBoxLayout(card);
        vlGroup->setContentsMargins(12, 10, 12, 10);
        vlGroup->setSpacing(6);
        titleLbl = new QLabel(card);
        titleLbl->setProperty("role", "cardTitle");
        vlGroup->addWidget(titleLbl);
        auto* rowL = new QHBoxLayout();
        rowL->setSpacing(10);
        vlGroup->addLayout(rowL);
        return {card, rowL};
    };

    auto addField = [](QFrame* parentCard, QHBoxLayout* rowL, const QString& lbl, QWidget* w) {
        auto* col = new QVBoxLayout();
        col->setSpacing(2);
        auto* l = new QLabel(lbl, parentCard);
        l->setProperty("role", "muted");
        col->addWidget(l);
        col->addWidget(w);
        rowL->addLayout(col);
    };

    auto [velCard, velL] = makePolicyGroup(lblP3VelTitle_);
    spnVelMax_ = new QSpinBox(velCard);
    spnVelMax_->setRange(1, 50);
    spnVelMax_->setValue(state_.velocityRule() ? state_.velocityRule()->getMaxTransactions() : 5);
    addField(velCard, velL, "Max Tx", spnVelMax_);

    spnVelWin_ = new QSpinBox(velCard);
    spnVelWin_->setRange(10, 600);
    spnVelWin_->setValue(state_.velocityRule() ? state_.velocityRule()->getWindowSeconds() : 60);
    addField(velCard, velL, "Window (s)", spnVelWin_);
    policyRow->addWidget(velCard, 1);

    auto [amtCard, amtL] = makePolicyGroup(lblP3AmtTitle_);
    spnHighAmt_ = new QDoubleSpinBox(amtCard);
    spnHighAmt_->setRange(100.0, 1000000.0);
    spnHighAmt_->setDecimals(0);
    spnHighAmt_->setValue(state_.highAmountRule() ? state_.highAmountRule()->getMaxAmountThreshold() : 3000.0);
    addField(amtCard, amtL, "Limit ($)", spnHighAmt_);

    spnHighMult_ = new QDoubleSpinBox(amtCard);
    spnHighMult_->setRange(1.5, 20.0);
    spnHighMult_->setSingleStep(0.5);
    spnHighMult_->setValue(state_.highAmountRule() ? state_.highAmountRule()->getMultiplierThreshold() : 3.0);
    addField(amtCard, amtL, "Multiplier (x)", spnHighMult_);
    policyRow->addWidget(amtCard, 1);

    auto [wCard, wL] = makePolicyGroup(lblP3WTitle_);
    const auto& pol = state_.txService_.getRiskEngine().getPolicy();
    spnWRules_ = new QDoubleSpinBox(wCard);
    spnWRules_->setRange(0.0, 1.0);
    spnWRules_->setSingleStep(0.05);
    spnWRules_->setValue(pol.weight_rules);
    addField(wCard, wL, "w_rules", spnWRules_);

    spnWMl_ = new QDoubleSpinBox(wCard);
    spnWMl_->setRange(0.0, 1.0);
    spnWMl_->setSingleStep(0.05);
    spnWMl_->setValue(pol.weight_ml);
    addField(wCard, wL, "w_ml", spnWMl_);

    spnWProfile_ = new QDoubleSpinBox(wCard);
    spnWProfile_->setRange(0.0, 1.0);
    spnWProfile_->setSingleStep(0.05);
    spnWProfile_->setValue(pol.weight_profile);
    addField(wCard, wL, "w_profile", spnWProfile_);

    btnApplyRules_ = new QPushButton(wCard);
    btnApplyRules_->setProperty("variant", "primary");
    btnApplyRules_->setCursor(Qt::PointingHandCursor);
    connect(btnApplyRules_, &QPushButton::clicked, this, &MainWindow::handleApplyRulePolicySettings);
    wL->addWidget(btnApplyRules_, 0, Qt::AlignBottom);
    policyRow->addWidget(wCard, 2);

    vl->addLayout(policyRow);

    return page;
}

// ============================================================================
// PAGE 4: MÔ HÌNH HỌC MÁY & DỮ LIỆU (NativeMLPredictor)
// ============================================================================
QWidget* MainWindow::createMlDatasetPage() {
    auto* outer = new QWidget(this);
    auto* outerLayout = new QVBoxLayout(outer);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    auto* scrollArea = new QScrollArea(outer);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    outerLayout->addWidget(scrollArea);

    auto* page = new QWidget();
    auto* vl = new QVBoxLayout(page);
    vl->setContentsMargins(18, 16, 18, 16);
    vl->setSpacing(14);

    lblP4Title_ = new QLabel(page);
    lblP4Title_->setProperty("role", "pageTitle");
    lblP4Sub_ = new QLabel(page);
    lblP4Sub_->setProperty("role", "subtitle");
    lblP4Sub_->setWordWrap(true);
    vl->addWidget(lblP4Title_);
    vl->addWidget(lblP4Sub_);

    // 3 Thẻ tổng quan mô hình
    auto* statsRow = new QHBoxLayout();
    statsRow->setSpacing(12);

    auto makeMetric = [&](const QString& label, const QString& val, const QString& colorHex, QLabel** outVal = nullptr) -> QFrame* {
        auto* c = new QFrame(page);
        c->setProperty("card", true);
        auto* l = new QVBoxLayout(c);
        l->setContentsMargins(16, 14, 16, 14);
        l->setSpacing(6);
        auto* lt = new QLabel(label, c);
        lt->setProperty("role", "subtitle");
        auto* lv = new QLabel(val, c);
        lv->setStyleSheet(QString("color: %1; font-family: 'JetBrains Mono', Consolas; font-size: 16px; font-weight: 800;").arg(colorHex));
        l->addWidget(lt);
        l->addWidget(lv);
        if (outVal) *outVal = lv;
        return c;
    };

    statsRow->addWidget(makeMetric("Algorithm", "Logistic Regression (C++17)", NeonTheme::NEON_CYAN), 1);
    statsRow->addWidget(makeMetric("Weights Source", state_.mlModelPath(), NeonTheme::NEON_EMERALD), 2);
    statsRow->addWidget(makeMetric("Optimal Threshold (JSON)", QString::number(state_.mlOptimalThreshold(), 'f', 4), NeonTheme::NEON_AMBER, &lblMlThreshold_), 1);
    vl->addLayout(statsRow);

    // Hàng thống kê Dataset CSV + Nút Train & Reload
    auto* dataRow = new QHBoxLayout();
    dataRow->setSpacing(12);
    dataRow->addWidget(makeMetric("Dataset Rows (CSV)", "0", NeonTheme::NEON_CYAN, &lblMlDatasetRows_), 1);
    dataRow->addWidget(makeMetric("Normal Rows", "0", NeonTheme::NEON_EMERALD, &lblMlNormalRows_), 1);
    dataRow->addWidget(makeMetric("Fraud / Blocked Rows", "0", NeonTheme::NEON_CRIMSON, &lblMlFraudRows_), 1);
    dataRow->addWidget(makeMetric("Fraud Rate", "0.00%", NeonTheme::NEON_AMBER, &lblMlFraudRate_), 1);

    auto* actionBox = new QVBoxLayout();
    actionBox->setSpacing(6);
    btnRetrainMl_ = new QPushButton("Train lại Model (train_model.py)", page);
    btnRetrainMl_->setProperty("variant", "primary");
    btnRetrainMl_->setMinimumHeight(34);
    btnReloadMl_ = new QPushButton("Nạp lại Model & CSV", page);
    btnReloadMl_->setMinimumHeight(30);
    lblMlTrainStatus_ = new QLabel("Tự động cập nhật khi dữ liệu thay đổi", page);
    lblMlTrainStatus_->setStyleSheet("color: #94A3B8; font-size: 11px;");
    actionBox->addWidget(btnRetrainMl_);
    actionBox->addWidget(btnReloadMl_);
    actionBox->addWidget(lblMlTrainStatus_);
    dataRow->addLayout(actionBox);
    vl->addLayout(dataRow);

    connect(btnRetrainMl_, &QPushButton::clicked, this, [this]() {
        triggerTrainModel(false);
    });
    connect(btnReloadMl_, &QPushButton::clicked, this, [this]() {
        state_.reloadMLAndDataset();
        refreshMlPage();
        refreshDashboardWidgets();
    });

    // Thẻ Công thức Sigmoid & Trọng số
    auto* formulaCard = new QFrame(page);
    formulaCard->setProperty("card", true);
    auto* fl = new QVBoxLayout(formulaCard);
    fl->setContentsMargins(16, 14, 16, 14);
    fl->setSpacing(10);

    auto* lblFTitle = new QLabel("Sigmoid Inference & Risk Fusion Formula", formulaCard);
    lblFTitle->setProperty("role", "sectionTitle");
    fl->addWidget(lblFTitle);

    auto* fBox = new QFrame(formulaCard);
    fBox->setObjectName("formulaBox");
    auto* fbl = new QVBoxLayout(fBox);
    fbl->setContentsMargins(14, 12, 14, 12);
    fbl->setSpacing(6);

    lblMlEq1_ = new QLabel(fBox);
    lblMlEq1_->setProperty("role", "mono");
    lblMlEq1_->setWordWrap(true);

    auto* eq2 = new QLabel("P(fraud) = 1 / (1 + exp(-z))    |    RiskScore = 0.5 · RuleScore + 0.4 · (P · 100) + 0.1 · ProfileScore", fBox);
    eq2->setStyleSheet("color: #00FF9D; font-family: 'JetBrains Mono', Consolas; font-size: 12px; font-weight: 700;");
    eq2->setWordWrap(true);

    fbl->addWidget(lblMlEq1_);
    fbl->addWidget(eq2);
    fl->addWidget(fBox);
    vl->addWidget(formulaCard);

    // 4 Đặc trưng thực tế từ FeatureExtractor + NativeMLPredictor
    auto* featCard = new QFrame(page);
    featCard->setProperty("card", true);
    auto* fcl = new QVBoxLayout(featCard);
    fcl->setContentsMargins(16, 14, 16, 14);
    fcl->setSpacing(10);

    auto* lblFeats = new QLabel("FeatureExtractor — 4 Active Input Features", featCard);
    lblFeats->setProperty("role", "sectionTitle");
    fcl->addWidget(lblFeats);

    auto* grid = new QGridLayout();
    grid->setSpacing(12);
    struct FeatMeta { QString name; QLabel** weightLbl; QString desc; };
    const QVector<FeatMeta> feats = {
        {"amount",          &lblMlWAmount_,
         "Giá trị giao dịch tính bằng USD. Giao dịch vượt ngưỡng lớn làm tăng mạnh log-odds gian lận."},
        {"velocity_count",  &lblMlWVelocity_,
         "Số lượng giao dịch trong cửa sổ trượt 60 giây (Deque sliding window)."},
        {"geo_distance_km", &lblMlWDistance_,
         "Khoảng cách địa lý tính theo công thức Haversine giữa vị trí hiện tại và lịch sử gần nhất."},
        {"is_device_risk",  &lblMlWDeviceRisk_,
         "Cờ nhị phân (0/1) đánh dấu máy ảo (is_virtual) hoặc thiết bị có dấu hiệu tấn công (is_hacker)."}
    };

    mlFeatWeightLabels_.clear();
    for (int i = 0; i < feats.size(); ++i) {
        auto* fc = new QFrame(featCard);
        fc->setProperty("subcard", true);
        auto* l = new QVBoxLayout(fc);
        l->setContentsMargins(12, 10, 12, 10);
        l->setSpacing(4);

        auto* top = new QHBoxLayout();
        auto* n = new QLabel(feats[i].name, fc);
        n->setProperty("badge", "feature");
        auto* w = new QLabel("w = 0.0000", fc);
        w->setProperty("role", "monoValue");
        if (feats[i].weightLbl) *(feats[i].weightLbl) = w;
        mlFeatWeightLabels_.push_back(w);
        top->addWidget(n);
        top->addStretch();
        top->addWidget(w);

        auto* d = new QLabel(feats[i].desc, fc);
        d->setProperty("role", "subtitle");
        d->setWordWrap(true);

        l->addLayout(top);
        l->addWidget(d);
        grid->addWidget(fc, i / 2, i % 2);
    }
    fcl->addLayout(grid);
    vl->addWidget(featCard);

    // Interactive ML Risk Simulator (What-If Sandbox)
    auto* simCard = new QFrame(page);
    simCard->setProperty("card", true);
    auto* scl = new QVBoxLayout(simCard);
    scl->setContentsMargins(16, 14, 16, 14);
    scl->setSpacing(10);

    auto* lblSimTitle = new QLabel("ML Risk Simulator (What-If Sandbox)", simCard);
    lblSimTitle->setProperty("role", "sectionTitle");
    auto* lblSimSub = new QLabel("Kéo thanh trượt để mô phỏng giao dịch theo trọng số thực tế trong data/model_weights.json", simCard);
    lblSimSub->setProperty("role", "subtitle");
    scl->addWidget(lblSimTitle);
    scl->addWidget(lblSimSub);

    auto* simBody = new QHBoxLayout();
    simBody->setSpacing(18);

    auto* slidersCol = new QVBoxLayout();
    slidersCol->setSpacing(8);

    auto addSliderRow = [&](const QString& label, int minV, int maxV, int initV, QSlider*& sldOut, QLabel*& valOut) {
        auto* row = new QHBoxLayout();
        row->setSpacing(10);
        auto* lbl = new QLabel(label, simCard);
        lbl->setFixedWidth(140);
        lbl->setProperty("role", "mono");
        sldOut = new QSlider(Qt::Horizontal, simCard);
        sldOut->setRange(minV, maxV);
        sldOut->setValue(initV);
        valOut = new QLabel(QString::number(initV), simCard);
        valOut->setFixedWidth(74);
        valOut->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        valOut->setProperty("role", "monoValue");
        row->addWidget(lbl);
        row->addWidget(sldOut, 1);
        row->addWidget(valOut);
        slidersCol->addLayout(row);
    };

    addSliderRow("amount ($)", 10, 15000, 1200, sldSimAmount_, lblSimAmountVal_);
    addSliderRow("velocity_count", 1, 15, 2, sldSimVelocity_, lblSimVelocityVal_);
    addSliderRow("geo_distance_km", 0, 5000, 25, sldSimDistance_, lblSimDistanceVal_);

    auto* devRow = new QHBoxLayout();
    auto* lblDev = new QLabel("is_device_risk (0/1)", simCard);
    lblDev->setFixedWidth(140);
    lblDev->setProperty("role", "mono");
    swSimDevice_ = new NeonToggleSwitch(false, simCard);
    lblSimFormulaVal_ = new QLabel(simCard);
    lblSimFormulaVal_->setProperty("role", "mono");
    devRow->addWidget(lblDev);
    devRow->addWidget(swSimDevice_);
    devRow->addSpacing(12);
    devRow->addWidget(lblSimFormulaVal_, 1);
    slidersCol->addLayout(devRow);

    mlSimGauge_ = new RiskGaugeWidget(simCard);
    mlSimGauge_->setFixedSize(200, 128);

    simBody->addLayout(slidersCol, 1);
    simBody->addWidget(mlSimGauge_, 0, Qt::AlignVCenter);
    scl->addLayout(simBody);
    vl->addWidget(simCard);

    connect(sldSimAmount_,   &QSlider::valueChanged, this, [this](int) { updateMlSimulator(); });
    connect(sldSimVelocity_, &QSlider::valueChanged, this, [this](int) { updateMlSimulator(); });
    connect(sldSimDistance_, &QSlider::valueChanged, this, [this](int) { updateMlSimulator(); });
    connect(swSimDevice_,    &QAbstractButton::toggled, this, [this](bool) { updateMlSimulator(); });
    updateMlSimulator();

    vl->addStretch();

    scrollArea->setWidget(page);
    return outer;
}

// ============================================================================
// REFRESH & INTERACTION LOGIC
// ============================================================================
void MainWindow::refreshDashboardWidgets() {
    lblKpiTotalVal_->setText(QString::number(state_.countTotalSample));
    lblKpiApproveVal_->setText(QString::number(state_.countApproved));
    lblKpiReviewVal_->setText(QString::number(state_.countReview));
    lblKpiBlockVal_->setText(QString::number(state_.countBlocked));

    donutChart_->setCounts(state_.countApproved, state_.countReview, state_.countBlocked);

    const double total = std::max(1, state_.countApproved + state_.countReview + state_.countBlocked);
    lblLegendApprove_->setText(QString("● APPROVE  %1 (%2%)")
                                   .arg(state_.countApproved)
                                   .arg(100.0 * state_.countApproved / total, 0, 'f', 1));
    lblLegendReview_->setText(QString("● REVIEW   %1 (%2%)")
                                  .arg(state_.countReview)
                                  .arg(100.0 * state_.countReview / total, 0, 'f', 1));
    lblLegendBlock_->setText(QString("● BLOCK    %1 (%2%)")
                                 .arg(state_.countBlocked)
                                 .arg(100.0 * state_.countBlocked / total, 0, 'f', 1));

    bellBtn_->setText(QString("🔔 %1").arg(state_.priorityAlerts.size()));

    // Cập nhật Sparklines từ dữ liệu thật theo ngày trong state_.dailyCounts
    if (!state_.dailyCounts.isEmpty()) {
        QVector<double> sTotal, sApp, sRev, sBlk;
        int cumTotal = 0, cumApp = 0, cumRev = 0, cumBlk = 0;
        const auto keys = state_.dailyCounts.keys();
        const int startIdx = std::max(0, static_cast<int>(keys.size()) - 7);
        for (int i = startIdx; i < keys.size(); ++i) {
            const auto& p = state_.dailyCounts[keys[i]];
            cumApp += p.first;
            cumRev += p.second;
            cumTotal += p.first + p.second;
            sTotal.push_back(cumTotal);
            sApp.push_back(cumApp);
            sRev.push_back(cumRev);
            sBlk.push_back(std::max(0, p.second));
        }
        if (sTotal.size() == 1) {
            sTotal.prepend(0); sApp.prepend(0); sRev.prepend(0); sBlk.prepend(0);
        }
        sparkTotal_->setData(sTotal);
        sparkApprove_->setData(sApp);
        sparkReview_->setData(sRev);
        sparkBlock_->setData(sBlk);
    }

    handleDaysFilterChanged(cmbDays_->currentIndex());
}

void MainWindow::handleDaysFilterChanged(int index) {
    const bool isVi = (I18n::instance().language() == Language::VIETNAMESE);
    trendChart_->setLegendLabels(isVi ? "Hợp lệ" : "Valid", isVi ? "Đáng ngờ" : "Suspicious");
    QStringList labels;
    QVector<double> validSeries, suspSeries;

    if (index <= 0 && !state_.waveBuckets.isEmpty()) {
        // Nhịp sóng dao động theo 24 cửa sổ giao dịch liên tiếp (Dual-Axis rõ nét)
        trendChart_->setDualAxisEnabled(true);
        for (const auto& wb : state_.waveBuckets) {
            labels << wb.label;
            validSeries.push_back(wb.validCount);
            suspSeries.push_back(wb.suspiciousCount);
        }
    } else {
        trendChart_->setDualAxisEnabled(true);
        const int maxPoints = (index == 2) ? 30 : 7;
        const auto keys = state_.dailyCounts.keys();
        const int startIdx = std::max(0, static_cast<int>(keys.size()) - maxPoints);
        for (int i = startIdx; i < keys.size(); ++i) {
            labels << keys[i].toString("MM-dd");
            const auto& p = state_.dailyCounts[keys[i]];
            validSeries.push_back(p.first);
            suspSeries.push_back(p.second);
        }
    }
    if (labels.size() < 2) {
        labels = {"Start", "Now"};
        validSeries = {0.0, static_cast<double>(state_.countApproved)};
        suspSeries = {0.0, static_cast<double>(state_.countReview + state_.countBlocked)};
    }
    trendChart_->setSeries(labels, validSeries, suspSeries);
}

void MainWindow::refreshRecentTable() {
    const QString filter = txtSearch_->text().trimmed();
    tableRecent_->setRowCount(0);

    int idx = 1;
    for (const auto& tx : state_.recentTransactions) {
        const QString combined = QString("%1 %2 %3 %4 %5")
                                     .arg(tx.txId, tx.customerName, tx.decision, tx.location)
                                     .arg(tx.amount, 0, 'f', 2);
        if (!filter.isEmpty() && !combined.contains(filter, Qt::CaseInsensitive)) {
            continue;
        }

        const int row = tableRecent_->rowCount();
        tableRecent_->insertRow(row);
        tableRecent_->setItem(row, 0, makeItem(QString::number(idx++), Qt::AlignCenter, QColor(NeonTheme::TEXT_MUTED), true));
        tableRecent_->setItem(row, 1, makeItem(tx.txId, Qt::AlignVCenter | Qt::AlignLeft, QColor(NeonTheme::NEON_CYAN), true, true));
        tableRecent_->setItem(row, 2, makeItem(tx.timestamp, Qt::AlignCenter, QColor(NeonTheme::TEXT_SECONDARY), true));
        tableRecent_->setItem(row, 3, makeItem(QString("$%1").arg(tx.amount, 0, 'f', 2), Qt::AlignVCenter | Qt::AlignRight, QColor(NeonTheme::TEXT_PRIMARY), true, true));
        tableRecent_->setItem(row, 4, makeItem(QString("%1 / 60s").arg(tx.velocity60s), Qt::AlignCenter,
                                               tx.velocity60s > 5 ? QColor(NeonTheme::NEON_CRIMSON) : QColor(NeonTheme::TEXT_PRIMARY), true));

        auto* devPill = makeNeonStatusPill(tx.deviceRisk ? "HIGH" : "LOW", tableRecent_);
        tableRecent_->setItem(row, 5, makeItem("", Qt::AlignCenter));
        tableRecent_->setCellWidget(row, 5, devPill);

        tableRecent_->setItem(row, 6, makeItem(QString("%1%").arg(tx.mlProbability * 100.0, 0, 'f', 1), Qt::AlignCenter, QColor(NeonTheme::NEON_CYAN), true));
        tableRecent_->setItem(row, 7, makeItem(QString::number(tx.riskScore, 'f', 1), Qt::AlignCenter, NeonTheme::decisionColor(tx.decision), true, true));

        auto* decPill = makeNeonStatusPill(tx.decision, tableRecent_);
        tableRecent_->setItem(row, 8, makeItem("", Qt::AlignCenter));
        tableRecent_->setCellWidget(row, 8, decPill);
    }

    const bool empty = (tableRecent_->rowCount() == 0);
    tableRecent_->setVisible(!empty);
    if (recentEmptyBox_) recentEmptyBox_->setVisible(empty);
}

void MainWindow::refreshPriorityAlerts() {
    clearLayout(alertsListLayout_);
    const int limit = std::min(3, static_cast<int>(state_.priorityAlerts.size()));
    for (int i = 0; i < limit; ++i) {
        const auto& a = state_.priorityAlerts[i];
        auto* card = new QFrame();
        card->setProperty("alertSeverity", a.severity);
        auto* vl = new QVBoxLayout(card);
        vl->setContentsMargins(10, 8, 10, 8);
        vl->setSpacing(4);

        auto* top = new QHBoxLayout();
        auto* idLbl = new QLabel(a.alertId, card);
        idLbl->setProperty("role", "mono");
        auto* ruleBadge = new QLabel(a.ruleName, card);
        ruleBadge->setProperty("badge", a.severity == "critical" ? "block" : "review");
        auto* timeLbl = new QLabel(a.timeStr, card);
        timeLbl->setProperty("role", "muted");
        top->addWidget(idLbl);
        top->addWidget(ruleBadge);
        top->addStretch();
        top->addWidget(timeLbl);

        auto* mid = new QHBoxLayout();
        auto* titleLbl = new QLabel(a.title, card);
        titleLbl->setStyleSheet("color: #F8FAFC; font-weight: 700; font-size: 12px;");
        auto* scoreLbl = new QLabel(QString::number(a.score, 'f', 1), card);
        scoreLbl->setStyleSheet(QString("color: %1; font-family: 'JetBrains Mono', Consolas; font-weight: 800;")
                                    .arg(a.severity == "critical" ? NeonTheme::NEON_CRIMSON : NeonTheme::NEON_AMBER));
        mid->addWidget(titleLbl, 1);
        mid->addWidget(scoreLbl);

        auto* detLbl = new QLabel(a.details, card);
        detLbl->setProperty("role", "muted");
        detLbl->setWordWrap(true);

        vl->addLayout(top);
        vl->addLayout(mid);
        vl->addWidget(detLbl);
        alertsListLayout_->addWidget(card);
    }
}

void MainWindow::handleSearchChanged(const QString&) {
    refreshRecentTable();
}

void MainWindow::handleRecentTableClicked(int row, int) {
    if (row < 0 || row >= tableRecent_->rowCount() || !tableRecent_->item(row, 1)) return;
    const QString txId = tableRecent_->item(row, 1)->text();
    for (int i = 0; i < state_.recentTransactions.size(); ++i) {
        if (state_.recentTransactions[i].txId != txId) continue;
        TransactionRowRecord tx = state_.recentTransactions[i];

        QDialog dlg(this);
        dlg.setWindowTitle(QString("Transaction Inspection — %1").arg(tx.txId));
        dlg.setMinimumWidth(480);
        auto* root = new QVBoxLayout(&dlg);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(12);

        auto* headRow = new QHBoxLayout();
        auto* lblId = new QLabel(tx.txId, &dlg);
        lblId->setProperty("role", "pageTitle");
        lblId->setStyleSheet("color: #00E5FF; font-family: 'JetBrains Mono', Consolas;");
        headRow->addWidget(lblId);
        headRow->addStretch();
        headRow->addWidget(makeNeonStatusPill(tx.decision, &dlg));
        root->addLayout(headRow);

        auto* metaCard = new QFrame(&dlg);
        metaCard->setProperty("subcard", true);
        auto* mg = new QGridLayout(metaCard);
        mg->setContentsMargins(12, 10, 12, 10);
        mg->setSpacing(6);
        auto addMeta = [&](int r, int c, const QString& k, const QString& v) {
            auto* lk = new QLabel(k, metaCard);
            lk->setProperty("role", "muted");
            auto* lv = new QLabel(v, metaCard);
            lv->setProperty("role", "monoValue");
            mg->addWidget(lk, r, c * 2);
            mg->addWidget(lv, r, c * 2 + 1);
        };
        addMeta(0, 0, "Customer:", QString("%1 (%2)").arg(tx.customerName, tx.customerId));
        addMeta(0, 1, "Amount:", QString("$%1 USD").arg(tx.amount, 0, 'f', 2));
        addMeta(1, 0, "Location:", tx.location);
        addMeta(1, 1, "Velocity (60s):", QString("%1 tx").arg(tx.velocity60s));
        addMeta(2, 0, "Device Risk:", tx.deviceRisk ? "HIGH" : "LOW");
        addMeta(2, 1, "ML Prob:", QString("%1%").arg(tx.mlProbability * 100.0, 0, 'f', 2));
        root->addWidget(metaCard);

        auto* scoreCard = new QFrame(&dlg);
        scoreCard->setProperty("card", true);
        auto* sl = new QVBoxLayout(scoreCard);
        sl->setContentsMargins(12, 10, 12, 10);
        sl->setSpacing(8);
        auto addBar = [&](const QString& label, double val, const QString& chunkHex) {
            auto* rowL = new QHBoxLayout();
            auto* lbl = new QLabel(label, scoreCard);
            lbl->setFixedWidth(130);
            lbl->setProperty("role", "subtitle");
            auto* bar = new QProgressBar(scoreCard);
            bar->setRange(0, 100);
            bar->setValue(static_cast<int>(std::clamp(std::round(val), 0.0, 100.0)));
            bar->setFormat(QString("%1 / 100").arg(val, 0, 'f', 1));
            bar->setStyleSheet(QString("QProgressBar::chunk { background-color: %1; border-radius: 5px; }").arg(chunkHex));
            rowL->addWidget(lbl);
            rowL->addWidget(bar, 1);
            sl->addLayout(rowL);
        };
        addBar("Rule Score (50%)", tx.ruleScore, NeonTheme::NEON_CYAN);
        addBar("ML Score (40%)", tx.mlProbability * 100.0, NeonTheme::NEON_BLUE);
        addBar("Profile (10%)", tx.profileScore, NeonTheme::NEON_AMBER);
        addBar("Final Risk Score", tx.riskScore, NeonTheme::decisionColor(tx.decision).name());
        root->addWidget(scoreCard);

        auto* lblReason = new QLabel(QString("Reason: %1").arg(tx.primaryReason), &dlg);
        lblReason->setProperty("role", "subtitle");
        lblReason->setWordWrap(true);
        root->addWidget(lblReason);

        auto* btnRow = new QHBoxLayout();
        btnRow->addStretch();
        if (tx.decision == "CHALLENGE") {
            auto* btnOtp = new QPushButton("⚡ Verify OTP Now", &dlg);
            btnOtp->setProperty("variant", "warning");
            btnOtp->setCursor(Qt::PointingHandCursor);
            connect(btnOtp, &QPushButton::clicked, &dlg, [&, i]() {
                dlg.accept();
                promptOtpIfChallenge(state_.recentTransactions[i]);
                refreshDashboardWidgets();
                refreshRecentTable();
                refreshReviewQueueTable();
                refreshCustomersTable();
            });
            btnRow->addWidget(btnOtp);
        }
        auto* btnClose = new QPushButton("OK", &dlg);
        btnClose->setProperty("variant", "primary");
        connect(btnClose, &QPushButton::clicked, &dlg, &QDialog::accept);
        btnRow->addWidget(btnClose);
        root->addLayout(btnRow);

        dlg.exec();
        break;
    }
}

void MainWindow::promptOtpIfChallenge(TransactionRowRecord& tx) {
    if (tx.decision != "CHALLENGE") return;
    bool ok = false;
    const QString otp = QInputDialog::getText(
        this,
        "OTP Challenge Verification",
        QString("Giao dịch %1 ($%2) có mức rủi ro trung bình (%3/100).\n"
                "Nhập mã OTP (mặc định: 123456) để xác thực:")
            .arg(tx.txId)
            .arg(tx.amount, 0, 'f', 2)
            .arg(tx.riskScore, 0, 'f', 1),
        QLineEdit::Normal,
        "123456",
        &ok);
    const bool verified = (ok && otp.trimmed() == "123456");
    state_.resolveChallengeOtp(tx, verified);
    if (!state_.recentTransactions.isEmpty() && state_.recentTransactions[0].txId == tx.txId) {
        state_.recentTransactions[0] = tx;
    }
}

void MainWindow::handleRunDemoScenario(int scenarioId) {
    auto tx = state_.runDemoScenario(scenarioId);
    promptOtpIfChallenge(tx);

    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshReviewQueueTable();
    refreshCustomersTable();
    refreshMlDatasetPage();
    triggerTrainModel(true);

    QMessageBox::information(
        this,
        "EPFD-RAS — Demo Scenario Result",
        QString("Giao dịch %1 (%2 — $%3)\nĐiểm rủi ro: %4 / 100\nQuyết định: %5\nChi tiết: %6")
            .arg(tx.txId, tx.customerName)
            .arg(tx.amount, 0, 'f', 2)
            .arg(tx.riskScore, 0, 'f', 1)
            .arg(tx.decision, tx.primaryReason));
}

void MainWindow::showCustomTxDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(TR("btn_custom_tx"));
    dlg.setMinimumWidth(580);

    auto* root = new QVBoxLayout(&dlg);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto* lblHint = new QLabel(
        "Bạn có thể chọn nhanh từ danh sách gợi ý hoặc gõ tự do bất kỳ Customer ID, Account ID, số tiền, tọa độ GPS, IP, số thẻ hay số lần quẹt thẻ (Velocity).",
        &dlg);
    lblHint->setProperty("role", "subtitle");
    lblHint->setWordWrap(true);
    root->addWidget(lblHint);

    auto* grid = new QGridLayout();
    grid->setSpacing(10);

    auto makeField = [&](int r, int c, const QString& label, QWidget* w) {
        auto* col = new QVBoxLayout();
        col->setSpacing(3);
        auto* l = new QLabel(label, &dlg);
        l->setProperty("role", "muted");
        col->addWidget(l);
        col->addWidget(w);
        grid->addLayout(col, r, c);
    };

    // Customer ID & Account ID: Editable ComboBox (vừa chọn nhanh vừa gõ tự do)
    auto* cmbCust = new QComboBox(&dlg);
    cmbCust->setEditable(true);
    for (const auto& c : state_.customers) {
        cmbCust->addItem(c.customerId);
    }
    if (cmbCust->lineEdit()) cmbCust->lineEdit()->setPlaceholderText("vd: CUST_ALICE hoặc CUST_TEST");

    auto* cmbAcct = new QComboBox(&dlg);
    cmbAcct->setEditable(true);
    auto populateAccts = [&]() {
        const QString cid = cmbCust->currentText().trimmed();
        const QString prevText = cmbAcct->currentText();
        cmbAcct->blockSignals(true);
        cmbAcct->clear();
        for (const auto& a : state_.accounts) {
            if (cid.isEmpty() || a.customerId == cid) {
                cmbAcct->addItem(a.accountId);
            }
        }
        if (cmbAcct->count() == 0 && !prevText.isEmpty()) {
            cmbAcct->setEditText(prevText);
        }
        cmbAcct->blockSignals(false);
    };
    connect(cmbCust, &QComboBox::currentTextChanged, &dlg, populateAccts);
    populateAccts();
    if (cmbAcct->lineEdit()) cmbAcct->lineEdit()->setPlaceholderText("vd: ACC_001 hoặc ACC_TEST");

    auto* cmbType = new QComboBox(&dlg);
    cmbType->addItems({"BUY", "WITHDRAW", "TOPUP", "TRANSFER"});

    auto* txtAmount = new QLineEdit("250.00", &dlg);
    txtAmount->setPlaceholderText("Nhập số tiền bất kỳ (vd: 45, 3500, 12000)");

    auto* txtVel = new QLineEdit("1", &dlg);
    txtVel->setPlaceholderText("Số lần giao dịch trong 60s (vd: 1, 6, 10)");

    auto* txtMerchant = new QLineEdit("Online Store", &dlg);
    txtMerchant->setPlaceholderText("Tên cửa hàng / điểm giao dịch");

    auto* txtCity = new QLineEdit("Da Nang", &dlg);
    txtCity->setPlaceholderText("Da Nang, Ha Noi, Paris, Tokyo...");
    auto* txtCountry = new QLineEdit("VN", &dlg);
    auto* txtLat = new QLineEdit("16.0544", &dlg);
    auto* txtLon = new QLineEdit("108.2022", &dlg);

    connect(txtCity, &QLineEdit::textChanged, &dlg, [&](const QString& city) {
        const QString c = city.trimmed().toLower();
        if (c == "paris") { txtCountry->setText("FR"); txtLat->setText("48.8566"); txtLon->setText("2.3522"); }
        else if (c == "ha noi" || c == "hanoi") { txtCountry->setText("VN"); txtLat->setText("21.0285"); txtLon->setText("105.8542"); }
        else if (c == "ho chi minh" || c == "hcm") { txtCountry->setText("VN"); txtLat->setText("10.8231"); txtLon->setText("106.6300"); }
        else if (c == "da nang") { txtCountry->setText("VN"); txtLat->setText("16.0544"); txtLon->setText("108.2022"); }
        else if (c == "tokyo") { txtCountry->setText("JP"); txtLat->setText("35.6762"); txtLon->setText("139.6503"); }
        else if (c == "singapore") { txtCountry->setText("SG"); txtLat->setText("1.3521"); txtLon->setText("103.8198"); }
        else if (c == "new york") { txtCountry->setText("US"); txtLat->setText("40.7128"); txtLon->setText("-74.0060"); }
        else if (c == "london") { txtCountry->setText("UK"); txtLat->setText("51.5074"); txtLon->setText("-0.1278"); }
    });

    auto* txtDevId = new QLineEdit("DEV_CUSTOM", &dlg);
    auto* txtIp = new QLineEdit("14.232.208.10", &dlg);
    auto* txtCard = new QLineEdit("411111******1111", &dlg);

    makeField(0, 0, "Customer ID (chọn hoặc tự nhập):", cmbCust);
    makeField(0, 1, "Account ID (chọn hoặc tự nhập):", cmbAcct);
    makeField(1, 0, "Loại giao dịch (Type):", cmbType);
    makeField(1, 1, "Số tiền — Amount ($):", txtAmount);
    makeField(2, 0, "Tần suất quẹt 60s (Velocity Burst):", txtVel);
    makeField(2, 1, "Merchant / Điểm thanh toán:", txtMerchant);
    makeField(3, 0, "Thành phố (City):", txtCity);
    makeField(3, 1, "Quốc gia (Country):", txtCountry);
    makeField(4, 0, "Vĩ độ (Latitude):", txtLat);
    makeField(4, 1, "Kinh độ (Longitude):", txtLon);
    makeField(5, 0, "Device ID:", txtDevId);
    makeField(5, 1, "Device IP:", txtIp);

    root->addLayout(grid);

    auto* lblCard = new QLabel("Số thẻ (Card Number):", &dlg);
    lblCard->setProperty("role", "muted");
    root->addWidget(lblCard);
    root->addWidget(txtCard);

    auto* chkRow = new QHBoxLayout();
    auto* chkVirtual = new QCheckBox("Virtual / Emulator Device", &dlg);
    auto* chkHacker = new QCheckBox("Rooted / Compromised Device", &dlg);
    chkRow->addWidget(chkVirtual);
    chkRow->addWidget(chkHacker);
    root->addLayout(chkRow);

    auto* chkBypassDal = new QCheckBox(
        "Chấm điểm thuần RiskEngine (cho phép KH/TK tùy ý & không trừ tiền thật)",
        &dlg);
    chkBypassDal->setChecked(false);
    root->addWidget(chkBypassDal);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText("Chạy qua Engine");
    buttons->button(QDialogButtonBox::Ok)->setProperty("variant", "primary");
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    root->addWidget(buttons);

    if (dlg.exec() != QDialog::Accepted) return;

    bool amtOk = false;
    const double parsedAmt = txtAmount->text().trimmed().toDouble(&amtOk);
    if (!amtOk) {
        QMessageBox::warning(this, "Invalid Amount", "Vui lòng nhập số tiền hợp lệ (số thực).");
        return;
    }

    bool velOk = false;
    int burstCount = txtVel->text().trimmed().toInt(&velOk);
    if (!velOk || burstCount < 1) burstCount = 1;
    burstCount = std::min(burstCount, 50);

    CustomTxInput in;
    in.customerId = cmbCust->currentText().trimmed();
    if (in.customerId.isEmpty()) in.customerId = "CUST_CUSTOM";
    in.accountId = cmbAcct->currentText().trimmed();
    if (in.accountId.isEmpty()) in.accountId = "ACC_CUSTOM";
    in.amount = parsedAmt;
    in.city = txtCity->text().trimmed();
    in.country = txtCountry->text().trimmed();
    bool latOk = false, lonOk = false;
    const double parsedLat = txtLat->text().trimmed().toDouble(&latOk);
    const double parsedLon = txtLon->text().trimmed().toDouble(&lonOk);
    in.lat = latOk ? parsedLat : 16.0544;
    in.lon = lonOk ? parsedLon : 108.2022;
    in.deviceId = txtDevId->text().trimmed().isEmpty() ? "DEV_CUSTOM" : txtDevId->text().trimmed();
    in.deviceIp = txtIp->text().trimmed();
    in.cardNumber = txtCard->text().trimmed();
    in.merchantName = txtMerchant->text().trimmed();
    in.isVirtual = chkVirtual->isChecked();
    in.isHacker = chkHacker->isChecked();
    in.bypassDalCheck = chkBypassDal->isChecked();

    TransactionType txType = TransactionType::BUY;
    const QString typeStr = cmbType->currentText();
    if (typeStr == "WITHDRAW") txType = TransactionType::WITHDRAW;
    else if (typeStr == "TOPUP") txType = TransactionType::TOPUP;
    else if (typeStr == "TRANSFER") txType = TransactionType::TRANSFER;

    auto tx = state_.executeEngineTransaction(in, txType, burstCount > 1, burstCount);
    promptOtpIfChallenge(tx);

    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshReviewQueueTable();
    refreshCustomersTable();
    refreshMlDatasetPage();

    if (tableRecent_->rowCount() > 0) {
        tableRecent_->selectRow(0);
        handleRecentTableClicked(0, 1);
    }
}

void MainWindow::handleRuleToggled(const QString& ruleKey, bool enabled) {
    state_.setRuleEnabled(ruleKey, enabled);
}

// ============================================================================
// PAGE 1 SLOTS (CustomerDAL & AccountDAL)
// ============================================================================
void MainWindow::refreshCustomersTable() {
    const QString prevCust = selectedCustomerId();
    tableCustomers_->setRowCount(0);

    for (const auto& c : state_.customers) {
        const int r = tableCustomers_->rowCount();
        tableCustomers_->insertRow(r);
        tableCustomers_->setItem(r, 0, makeItem(c.customerId, Qt::AlignCenter, QColor(NeonTheme::NEON_CYAN), true, true));
        tableCustomers_->setItem(r, 1, makeItem(c.fullName, Qt::AlignVCenter | Qt::AlignLeft, QColor(NeonTheme::TEXT_PRIMARY), false, true));
        tableCustomers_->setItem(r, 2, makeItem(c.email));
        tableCustomers_->setItem(r, 3, makeItem(c.phone, Qt::AlignCenter, QColor(NeonTheme::TEXT_SECONDARY), true));
        tableCustomers_->setItem(r, 4, makeItem(c.city, Qt::AlignCenter));
        tableCustomers_->setItem(r, 5, makeItem(c.riskTier, Qt::AlignCenter, NeonTheme::decisionColor(c.riskTier), true, true));
        tableCustomers_->setItem(r, 6, makeItem(c.kycVerified ? "VERIFIED" : "UNVERIFIED", Qt::AlignCenter,
                                                c.kycVerified ? QColor(NeonTheme::NEON_EMERALD) : QColor(NeonTheme::NEON_AMBER), true, true));
        tableCustomers_->setItem(r, 7, makeItem(QString::number(state_.countAccountsForCustomer(c.customerId)), Qt::AlignCenter, QColor(NeonTheme::NEON_CYAN), true, true));
    }

    int targetRow = 0;
    for (int r = 0; r < tableCustomers_->rowCount(); ++r) {
        if (tableCustomers_->item(r, 0)->text() == prevCust) {
            targetRow = r;
            break;
        }
    }
    if (tableCustomers_->rowCount() > 0) {
        tableCustomers_->selectRow(targetRow);
        refreshLinkedAccountsTable(tableCustomers_->item(targetRow, 0)->text());
    }
}

void MainWindow::refreshLinkedAccountsTable(const QString& customerId) {
    tableCustomerLinkedAccounts_->setRowCount(0);
    for (const auto& a : state_.accounts) {
        if (a.customerId != customerId) continue;
        const int r = tableCustomerLinkedAccounts_->rowCount();
        tableCustomerLinkedAccounts_->insertRow(r);
        tableCustomerLinkedAccounts_->setItem(r, 0, makeItem(a.accountId, Qt::AlignCenter, QColor(NeonTheme::NEON_CYAN), true, true));
        tableCustomerLinkedAccounts_->setItem(r, 1, makeItem(QString("$%1").arg(a.balance, 0, 'f', 2), Qt::AlignVCenter | Qt::AlignRight, QColor(NeonTheme::TEXT_PRIMARY), true, true));
        tableCustomerLinkedAccounts_->setItem(r, 2, makeItem(a.currency, Qt::AlignCenter, QColor(NeonTheme::TEXT_SECONDARY), true));
        tableCustomerLinkedAccounts_->setItem(r, 3, makeItem(a.status, Qt::AlignCenter, NeonTheme::decisionColor(a.status), true, true));
    }
    if (tableCustomerLinkedAccounts_->rowCount() > 0) {
        tableCustomerLinkedAccounts_->selectRow(0);
    }
}

QString MainWindow::selectedCustomerId() const {
    const int row = tableCustomers_->currentRow();
    if (row < 0 || !tableCustomers_->item(row, 0)) return {};
    return tableCustomers_->item(row, 0)->text();
}

QString MainWindow::selectedAccountId() const {
    const int row = tableCustomerLinkedAccounts_->currentRow();
    if (row < 0 || !tableCustomerLinkedAccounts_->item(row, 0)) return {};
    return tableCustomerLinkedAccounts_->item(row, 0)->text();
}

void MainWindow::handleCustomerSelected() {
    const QString cid = selectedCustomerId();
    if (!cid.isEmpty()) {
        refreshLinkedAccountsTable(cid);
    }
}

void MainWindow::handleAddCustomer() {
    QDialog dlg(this);
    dlg.setWindowTitle(TR("btn_add_cust"));
    dlg.setMinimumWidth(380);
    auto* form = new QFormLayout(&dlg);
    auto* txtName  = new QLineEdit(&dlg);
    auto* txtEmail = new QLineEdit(&dlg);
    auto* txtPhone = new QLineEdit(&dlg);
    auto* txtCity  = new QLineEdit(&dlg);
    txtCity->setText("Da Nang");

    form->addRow("Full Name:", txtName);
    form->addRow("Email:", txtEmail);
    form->addRow("Phone:", txtPhone);
    form->addRow("City:", txtCity);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    form->addRow(buttons);

    if (dlg.exec() == QDialog::Accepted && !txtName->text().trimmed().isEmpty()) {
        CustomerRecord c;
        c.customerId = state_.nextCustomerId();
        c.fullName = txtName->text().trimmed();
        c.email = txtEmail->text().trimmed().isEmpty() ? "customer@epfd.vn" : txtEmail->text().trimmed();
        c.phone = txtPhone->text().trimmed().isEmpty() ? "0905-000-000" : txtPhone->text().trimmed();
        c.city = txtCity->text().trimmed();
        c.riskTier = "NEW";
        c.kycVerified = false;
        state_.addAndSaveCustomer(c);
        refreshCustomersTable();
    }
}

void MainWindow::handleOpenAccount() {
    const QString cid = selectedCustomerId();
    if (cid.isEmpty()) return;
    bool ok = false;
    const double initBal = QInputDialog::getDouble(this, TR("btn_open_acct"),
                                                   QString("Initial Balance USD (%1):").arg(cid),
                                                   1000.0, 0.0, 1000000.0, 2, &ok);
    if (!ok) return;
    AccountRecord a;
    a.accountId = state_.nextAccountId();
    a.customerId = cid;
    a.balance = initBal;
    a.currency = "USD";
    a.status = "ACTIVE";
    state_.addAndSaveAccount(a);
    refreshCustomersTable();
}

void MainWindow::handleToggleKyc() {
    const QString cid = selectedCustomerId();
    for (auto& c : state_.customers) {
        if (c.customerId == cid) {
            c.kycVerified = !c.kycVerified;
            state_.updateAndSaveCustomer(c);
            break;
        }
    }
    refreshCustomersTable();
}

void MainWindow::handleChangeRiskTier() {
    const QString cid = selectedCustomerId();
    if (cid.isEmpty()) return;
    const QStringList tiers = {"NEW", "ESTABLISHED", "TRUSTED", "SUSPICIOUS", "BANNED"};
    bool ok = false;
    const QString chosen = QInputDialog::getItem(this, TR("btn_change_tier"),
                                                 QString("Select Risk Tier (%1):").arg(cid),
                                                 tiers, 0, false, &ok);
    if (!ok) return;
    for (auto& c : state_.customers) {
        if (c.customerId == cid) {
            c.riskTier = chosen;
            state_.updateAndSaveCustomer(c);
            break;
        }
    }
    refreshCustomersTable();
}

void MainWindow::handleAccountDeposit() {
    const QString aid = selectedAccountId();
    if (aid.isEmpty()) return;
    bool ok = false;
    const double amt = QInputDialog::getDouble(this, TR("btn_deposit"),
                                               QString("Deposit USD into %1:").arg(aid),
                                               500.0, 1.0, 1000000.0, 2, &ok);
    if (!ok) return;
    for (const auto& a : state_.accounts) {
        if (a.accountId == aid) {
            if (a.status != "ACTIVE") {
                QMessageBox::warning(this, "Account Blocked", "Account is FROZEN/CLOSED.");
                return;
            }
            auto tx = state_.recordAccountTransaction(a.customerId, a.accountId, true, amt);
            promptOtpIfChallenge(tx);
            if (tx.decision == "BLOCK" || tx.decision == "REVIEW") {
                QMessageBox::warning(this, "Transaction " + tx.decision,
                                     QString("Giao dịch nạp tiền bị %1 (Score: %2).\n%3")
                                         .arg(tx.decision).arg(tx.riskScore, 0, 'f', 1).arg(tx.primaryReason));
            }
            break;
        }
    }
    refreshLinkedAccountsTable(selectedCustomerId());
    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshReviewQueueTable();
    refreshMlDatasetPage();
    triggerTrainModel(true);
}

void MainWindow::handleAccountWithdraw() {
    const QString aid = selectedAccountId();
    if (aid.isEmpty()) return;
    bool ok = false;
    const double amt = QInputDialog::getDouble(this, TR("btn_withdraw"),
                                               QString("Withdraw USD from %1:").arg(aid),
                                               200.0, 1.0, 1000000.0, 2, &ok);
    if (!ok) return;
    for (const auto& a : state_.accounts) {
        if (a.accountId == aid) {
            if (a.status != "ACTIVE") {
                QMessageBox::warning(this, "Account Blocked", "Account is FROZEN/CLOSED.");
                return;
            }
            if (amt > a.balance) {
                QMessageBox::warning(this, "Insufficient Funds", "Withdrawal exceeds current balance.");
                return;
            }
            auto tx = state_.recordAccountTransaction(a.customerId, a.accountId, false, amt);
            promptOtpIfChallenge(tx);
            if (tx.decision == "BLOCK" || tx.decision == "REVIEW") {
                QMessageBox::warning(this, "Transaction " + tx.decision,
                                     QString("Giao dịch rút tiền bị %1 (Score: %2). Số dư được bảo toàn.\n%3")
                                         .arg(tx.decision).arg(tx.riskScore, 0, 'f', 1).arg(tx.primaryReason));
            }
            break;
        }
    }
    refreshLinkedAccountsTable(selectedCustomerId());
    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshReviewQueueTable();
    refreshMlDatasetPage();
    triggerTrainModel(true);
}

void MainWindow::handleAccountFreeze() {
    const QString aid = selectedAccountId();
    for (auto& a : state_.accounts) {
        if (a.accountId == aid) {
            a.status = "FROZEN";
            state_.updateAndSaveAccount(a);
            break;
        }
    }
    refreshLinkedAccountsTable(selectedCustomerId());
}

void MainWindow::handleAccountUnfreeze() {
    const QString aid = selectedAccountId();
    for (auto& a : state_.accounts) {
        if (a.accountId == aid) {
            a.status = "ACTIVE";
            state_.updateAndSaveAccount(a);
            break;
        }
    }
    refreshLinkedAccountsTable(selectedCustomerId());
}

// ============================================================================
// PAGE 2 SLOTS (Review Queue)
// ============================================================================
void MainWindow::refreshReviewQueueTable() {
    state_.sortReviewQueueDescending();
    tableReviewQueue_->setRowCount(0);
    for (const auto& item : state_.reviewQueue) {
        const int r = tableReviewQueue_->rowCount();
        tableReviewQueue_->insertRow(r);
        tableReviewQueue_->setItem(r, 0, makeItem(item.txId, Qt::AlignCenter, QColor(NeonTheme::NEON_CYAN), true, true));
        tableReviewQueue_->setItem(r, 1, makeItem(item.customerId, Qt::AlignCenter, QColor(NeonTheme::TEXT_PRIMARY), true));
        tableReviewQueue_->setItem(r, 2, makeItem(QString("$%1").arg(item.amount, 0, 'f', 2), Qt::AlignVCenter | Qt::AlignRight, QColor(NeonTheme::TEXT_PRIMARY), true, true));
        tableReviewQueue_->setItem(r, 3, makeItem(QString::number(item.riskScore, 'f', 1), Qt::AlignCenter, NeonTheme::decisionColor(item.recommendedAction), true, true));
        tableReviewQueue_->setItem(r, 4, makeItem(item.primaryReason));
        auto* actPill = makeNeonStatusPill(item.recommendedAction, tableReviewQueue_);
        tableReviewQueue_->setItem(r, 5, makeItem("", Qt::AlignCenter));
        tableReviewQueue_->setCellWidget(r, 5, actPill);
    }
    lblQueueCount_->setText(QString("%1 Pending").arg(state_.reviewQueue.size()));
    if (tableReviewQueue_->rowCount() > 0) {
        tableReviewQueue_->selectRow(0);
        handleReviewRowSelected();
    } else {
        txtReviewDetail_->setPlainText("PriorityQueue<RiskAssessment> is currently empty.");
        if (reviewGauge_) reviewGauge_->setScore(0.0, "EMPTY");
        if (barRuleScore_) barRuleScore_->setValue(0.0);
        if (barMlScore_) barMlScore_->setValue(0.0);
        if (barProfileScore_) barProfileScore_->setValue(0.0);
    }
}

void MainWindow::handleReviewRowSelected() {
    const int r = tableReviewQueue_->currentRow();
    if (r < 0 || r >= state_.reviewQueue.size()) return;
    const auto& item = state_.reviewQueue[r];
    txtReviewDetail_->setPlainText(item.detailLog);
    if (reviewGauge_) reviewGauge_->setScore(item.riskScore, item.recommendedAction);
    if (barRuleScore_) barRuleScore_->setValue(item.ruleScore);
    if (barMlScore_) barMlScore_->setValue(item.mlScore);
    if (barProfileScore_) barProfileScore_->setValue(item.profileScore);
}

void MainWindow::handleReviewQueueApprove() {
    const int r = tableReviewQueue_->currentRow();
    if (r < 0 || r >= state_.reviewQueue.size()) return;
    const QString txId = state_.reviewQueue[r].txId;
    state_.approveReviewItem(r);
    refreshReviewQueueTable();
    refreshRecentTable();
    refreshDashboardWidgets();
    triggerTrainModel(true);
    QMessageBox::information(this, TR("btn_override_ok"),
                             QString("Đã ghi đè phê duyệt giao dịch %1 (đã đồng bộ PriorityQueue).").arg(txId));
}

void MainWindow::handleReviewQueueConfirmFraud() {
    const int r = tableReviewQueue_->currentRow();
    if (r < 0 || r >= state_.reviewQueue.size()) return;
    const QString txId = state_.reviewQueue[r].txId;
    const QString cid = state_.reviewQueue[r].customerId;
    state_.confirmFraudReviewItem(r);
    refreshReviewQueueTable();
    refreshRecentTable();
    refreshCustomersTable();
    refreshBlacklistTables();
    refreshDashboardWidgets();
    triggerTrainModel(true);
    QMessageBox::warning(this, TR("btn_confirm_fraud"),
                         QString("Đã xác nhận gian lận %1, đóng băng tài khoản & đặt BANNED cho %2.").arg(txId, cid));
}

// ============================================================================
// PAGE 3 SLOTS (Blacklist & Rule Policy)
// ============================================================================
void MainWindow::refreshBlacklistTables() {
    auto fillTable = [](QTableWidget* tbl, const QVector<BlacklistItemRecord>& items) {
        tbl->setRowCount(0);
        for (const auto& e : items) {
            const int r = tbl->rowCount();
            tbl->insertRow(r);
            tbl->setItem(r, 0, makeItem(e.value, Qt::AlignVCenter | Qt::AlignLeft, QColor(NeonTheme::NEON_CRIMSON), true, true));
            tbl->setItem(r, 1, makeItem(e.status, Qt::AlignCenter, QColor(NeonTheme::NEON_AMBER), true, true));
        }
    };
    fillTable(tableBlacklistIp_, state_.blacklistIps);
    fillTable(tableBlacklistCard_, state_.blacklistCards);
    fillTable(tableBlacklistAcc_, state_.blacklistAccounts);
}

void MainWindow::handleAddBlacklistEntry() {
    const QString val = txtBlacklistValue_->text().trimmed();
    if (val.isEmpty()) return;
    const int idx = cmbBlacklistType_->currentIndex();
    if (idx == 0) state_.addAndSaveBlacklist("IP", val);
    else if (idx == 1) state_.addAndSaveBlacklist("CARD", val);
    else state_.addAndSaveBlacklist("ACC", val);
    txtBlacklistValue_->clear();
    refreshBlacklistTables();
}

void MainWindow::handleRemoveBlacklistEntry() {
    auto removeSelectedFrom = [&](QTableWidget* tbl, const QString& type) -> bool {
        const int r = tbl->currentRow();
        if (r < 0 || !tbl->item(r, 0)) return false;
        state_.removeAndSaveBlacklist(type, tbl->item(r, 0)->text());
        return true;
    };
    if (removeSelectedFrom(tableBlacklistIp_, "IP") ||
        removeSelectedFrom(tableBlacklistCard_, "CARD") ||
        removeSelectedFrom(tableBlacklistAcc_, "ACC")) {
        refreshBlacklistTables();
    }
}

void MainWindow::handleApplyRulePolicySettings() {
    const double sumW = spnWRules_->value() + spnWMl_->value() + spnWProfile_->value();
    if (std::abs(sumW - 1.0) > 0.01) {
        QMessageBox::warning(
            this,
            "Invalid RiskPolicy Weights",
            QString("Tổng 3 trọng số (w_rules + w_ml + w_profile = %1) phải bằng 1.00.")
                .arg(sumW, 0, 'f', 2));
        return;
    }
    state_.updateRuleAndPolicySettings(
        spnVelMax_->value(),
        spnVelWin_->value(),
        30.0,
        spnHighAmt_->value(),
        spnHighMult_->value(),
        25.0,
        30.0,
        50.0,
        spnWRules_->value(),
        spnWMl_->value(),
        spnWProfile_->value()
    );
    retranslateUi();
    QMessageBox::information(this, "RiskEngine Policy Updated",
                             "Đã cập nhật ngưỡng Rules và trọng số RiskPolicy trực tiếp vào Engine.");
}

// ============================================================================
// PAGE 4 SLOTS (ML & Dataset)
// ============================================================================
void MainWindow::refreshMlDatasetPage() {
    if (lblMlThreshVal_) {
        lblMlThreshVal_->setText(QString::number(state_.mlOptimalThreshold(), 'f', 4));
    }
    if (lblDsTotalVal_) lblDsTotalVal_->setText(QString::number(state_.datasetStats.totalRows));
    if (lblDsNormalVal_) lblDsNormalVal_->setText(QString::number(state_.datasetStats.normalRows));
    if (lblDsFraudVal_) lblDsFraudVal_->setText(QString::number(state_.datasetStats.fraudRows));
    if (lblDsRateVal_) lblDsRateVal_->setText(QString("%1%").arg(state_.datasetStats.fraudRatePct, 0, 'f', 2));

    if (lblMlEq1_) {
        lblMlEq1_->setText(
            QString("z = %1 + (%2 · amount) + (%3 · velocity_count) + (%4 · geo_distance_km) + (%5 · is_device_risk)")
                .arg(state_.mlBias(), 0, 'f', 4)
                .arg(state_.mlWeightAt(0), 0, 'f', 4)
                .arg(state_.mlWeightAt(1), 0, 'f', 4)
                .arg(state_.mlWeightAt(2), 0, 'f', 4)
                .arg(state_.mlWeightAt(3), 0, 'f', 4));
    }
    for (int i = 0; i < mlFeatWeightLabels_.size(); ++i) {
        mlFeatWeightLabels_[i]->setText(QString("w = %1").arg(state_.mlWeightAt(i), 0, 'f', 4));
    }
}

void MainWindow::handleReloadMlModel() {
    const bool ok = state_.reloadMLModel();
    refreshMlDatasetPage();
    refreshDashboardWidgets();
    refreshRecentTable();
    refreshPriorityAlerts();
    refreshReviewQueueTable();
    QMessageBox::information(this, "Reload ML & Dataset",
                             ok ? "Đã nạp lại trọng số từ data/model_weights.json và data/transactions.csv."
                                : "Không đọc được file trọng số, đang dùng trọng số mặc định.");
}

// ============================================================================
// DIALOGS & I18N
// ============================================================================
void MainWindow::showAboutDialog() {
    QMessageBox::information(
        this,
        TR("btn_about"),
        "PBL2 — EPFD-RAS (Electronic Payment Fraud Detection & Risk Administration System)\n\n"
        "• Platform: C++17 + Qt6 Widgets (Qt6::Widgets, Qt6::Core, Qt6::Gui)\n"
        "• Risk Fusion: 0.5 × RuleScore + 0.4 × MLScore + 0.1 × ProfileScore\n"
        "• Active Rules (4): VelocityRule, HighAmountRule, BlacklistRule, DeviceRiskRule\n"
        "• ML Predictor: Native C++ Logistic Regression (data/model_weights.json)\n"
        "• Data Structures: Deque (60s Sliding Window), PriorityQueue (Max-Heap)");
}

void MainWindow::showDemoScenariosDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(TR("nav_demo"));
    dlg.setMinimumWidth(460);

    auto* vl = new QVBoxLayout(&dlg);
    vl->setContentsMargins(18, 16, 18, 16);
    vl->setSpacing(10);

    auto* title = new QLabel(TR("scen_bar_title"), &dlg);
    title->setProperty("role", "sectionTitle");
    vl->addWidget(title);

    auto addScen = [&](const QString& label, const QString& objName, int id) {
        auto* b = new QPushButton(label, &dlg);
        b->setObjectName(objName);
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, &dlg, [this, &dlg, id]() {
            dlg.accept();
            navDashboard_->setChecked(true);
            mainStack_->setCurrentIndex(0);
            handleRunDemoScenario(id);
        });
        vl->addWidget(b);
    };

    addScen(TR("scen_1_title") + "\n" + TR("scen_1_sub"), "btnScenarioNormal", 1);
    addScen(TR("scen_2_title") + "\n" + TR("scen_2_sub"), "btnScenarioVelocity", 2);
    addScen(TR("scen_3_title") + "\n" + TR("scen_3_sub"), "btnScenarioHighAmount", 3);

    dlg.exec();
}

void MainWindow::handleLanguageToggle() {
    I18n::instance().toggleLanguage();
}

void MainWindow::retranslateUi() {
    const bool isVi = (I18n::instance().language() == Language::VIETNAMESE);

    lblAppSub_->setText(TR("app_subtitle"));
    txtSearch_->setPlaceholderText(TR("ph_search"));
    btnAbout_->setText(TR("btn_about"));
    btnLang_->setText(isVi ? "🌐 VI / EN" : "🌐 EN / VI");
    lblEngineStatus_->setText(TR("engine_ready"));
    actLogout_->setText(TR("menu_logout"));

    navDashboard_->setText("◈  " + TR("nav_dashboard"));
    navCustomers_->setText("👥  " + TR("nav_customers"));
    navRiskEngine_->setText("⚡  " + TR("nav_risk_engine"));
    navBlacklist_->setText("🛡  " + TR("nav_blacklist"));
    navMlData_->setText("◎  " + TR("nav_ml_data"));
    navDemoBtn_->setText("▶  " + TR("nav_demo"));

    // Page 0
    lblPipe1Title_->setText(TR("pipe_s1_title"));
    lblPipe1Desc_->setText(TR("pipe_s1_desc"));
    lblPipe2Title_->setText(TR("pipe_s2_title"));
    lblPipe2Desc_->setText(TR("pipe_s2_desc"));
    lblPipe3Title_->setText(TR("pipe_s3_title"));

    lblKpiTotalTitle_->setText(TR("kpi_total"));
    lblKpiApproveTitle_->setText(TR("kpi_approve"));
    lblKpiReviewTitle_->setText(TR("kpi_review"));
    lblKpiBlockTitle_->setText(TR("kpi_block"));

    lblTrendTitle_->setText(TR("chart_trend_title"));
    lblDonutTitle_->setText(TR("chart_donut_title"));
    if (btnLivePulse_) {
        btnLivePulse_->setText(btnLivePulse_->isChecked() ? TR("pulse_on") : TR("pulse_off"));
    }

    const int curDayIdx = std::max(0, cmbDays_->currentIndex());
    cmbDays_->blockSignals(true);
    cmbDays_->clear();
    cmbDays_->addItems({TR("wave_live"), TR("days_7"), TR("days_30")});
    cmbDays_->setCurrentIndex(curDayIdx);
    cmbDays_->blockSignals(false);
    handleDaysFilterChanged(curDayIdx);

    if (lblRecentEmpty_) lblRecentEmpty_->setText(TR("empty_recent"));
    if (btnClearFilter_) btnClearFilter_->setText(TR("btn_clear_filter"));

    lblRecentTitle_->setText(TR("recent_title"));
    lblRecentHint_->setText(TR("recent_hint"));
    if (btnLiveStream_) {
        btnLiveStream_->setText(btnLiveStream_->isChecked() ? TR("stream_on") : TR("stream_off"));
    }
    tableRecent_->setHorizontalHeaderLabels({
        TR("col_idx"), TR("col_tx_id"), TR("col_time"), TR("col_amount"),
        TR("col_velocity"), TR("col_device"), TR("col_ml_prob"),
        TR("col_risk_score"), TR("col_decision")
    });

    lblScenTitle_->setText(TR("scen_bar_title"));
    btnScen1_->setText(TR("scen_1_title") + "\n" + TR("scen_1_sub"));
    btnScen2_->setText(TR("scen_2_title") + "\n" + TR("scen_2_sub"));
    btnScen3_->setText(TR("scen_3_title") + "\n" + TR("scen_3_sub"));
    if (btnCustomTx_) btnCustomTx_->setText(TR("btn_custom_tx"));

    // Right Panel
    lblAlertsTitle_->setText(TR("rp_alerts_title"));
    btnViewAllAlerts_->setText(TR("btn_view_all"));
    lblRulesTitle_->setText(TR("rp_rules_title"));
    for (int i = 0; i < ruleDescLabels_.size() && i < state_.rules.size(); ++i) {
        ruleDescLabels_[i]->setText(isVi ? state_.rules[i].descVi : state_.rules[i].descEn);
    }
    lblMlPanelTitle_->setText(TR("rp_ml_title"));
    lblMlLoadedBadge_->setText(TR("rp_ml_loaded"));

    // Page 1
    lblP1Title_->setText(TR("p1_title"));
    lblP1CustHeader_->setText(TR("p1_cust_table"));
    lblP1AcctHeader_->setText(TR("p1_acct_table"));
    btnAddCust_->setText(TR("btn_add_cust"));
    btnOpenAcct_->setText(TR("btn_open_acct"));
    btnToggleKyc_->setText(TR("btn_toggle_kyc"));
    btnChangeTier_->setText(TR("btn_change_tier"));
    btnDeposit_->setText(TR("btn_deposit"));
    btnWithdraw_->setText(TR("btn_withdraw"));
    btnFreeze_->setText(TR("btn_freeze"));
    btnUnfreeze_->setText(TR("btn_unfreeze"));
    tableCustomers_->setHorizontalHeaderLabels(isVi
        ? QStringList{"Mã KH", "Họ và Tên", "Email", "Số ĐT", "Địa Chỉ (City)", "Hạng Rủi Ro", "Xác Thực KYC", "Số TK Liên Kết"}
        : QStringList{"Cust ID", "Full Name", "Email", "Phone", "City", "Risk Tier", "KYC Status", "Linked Accounts"});
    tableCustomerLinkedAccounts_->setHorizontalHeaderLabels(isVi
        ? QStringList{"Mã Tài Khoản", "Số Dư", "Tiền Tệ (USD)", "Trạng Thái"}
        : QStringList{"Account ID", "Balance", "Currency (USD)", "Status"});

    // Page 2
    lblP2Title_->setText(TR("p2_title"));
    lblP2Sub_->setText(TR("p2_sub"));
    lblP2DetailTitle_->setText(TR("p2_detail_title"));
    btnOverrideOk_->setText(TR("btn_override_ok"));
    btnConfirmFraud_->setText(TR("btn_confirm_fraud"));
    btnRefreshQueue_->setText(TR("btn_refresh_queue"));
    tableReviewQueue_->setHorizontalHeaderLabels(isVi
        ? QStringList{"Mã GD", "Mã KH", "Số Tiền", "Điểm Rủi Ro", "Lý Do Chính", "Hành Động Đề Xuất"}
        : QStringList{"Tx ID", "Cust ID", "Amount", "Risk Score", "Primary Reason", "Recommended Action"});

    // Page 3
    lblP3Title_->setText(TR("p3_title"));
    lblP3Sub_->setText(TR("p3_sub"));
    const int blIdx = std::max(0, cmbBlacklistType_->currentIndex());
    cmbBlacklistType_->clear();
    cmbBlacklistType_->addItems({TR("bl_type_ip"), TR("bl_type_card"), TR("bl_type_acc")});
    cmbBlacklistType_->setCurrentIndex(blIdx);
    txtBlacklistValue_->setPlaceholderText(TR("ph_bl_value"));
    btnAddBlacklist_->setText(TR("btn_add_bl"));
    if (btnRemoveBlacklist_) btnRemoveBlacklist_->setText(TR("btn_remove_bl"));
    lblBlIpHeader_->setText(TR("bl_ip_table"));
    lblBlCardHeader_->setText(TR("bl_card_table"));
    if (lblBlAccHeader_) lblBlAccHeader_->setText(TR("bl_acc_table"));
    if (lblP3VelTitle_) lblP3VelTitle_->setText(TR("p3_policy_vel"));
    if (lblP3AmtTitle_) lblP3AmtTitle_->setText(TR("p3_policy_amt"));
    if (lblP3WTitle_) lblP3WTitle_->setText(TR("p3_policy_weights"));
    if (btnApplyRules_) btnApplyRules_->setText(TR("btn_apply_policy"));

    // Page 4
    lblP4Title_->setText(TR("p4_title"));
    lblP4Sub_->setText(TR("p4_sub"));
    if (btnReloadMl_) btnReloadMl_->setText(TR("btn_reload_ml"));
}

void MainWindow::refreshMlPage() {
    if (lblMlThreshold_) {
        lblMlThreshold_->setText(QString::number(state_.mlOptimalThreshold(), 'f', 4));
    }
    const int totalRows = state_.csvTotalRows;
    const int fraudRows = state_.csvFraudRows;
    const int normalRows = std::max(0, totalRows - fraudRows);
    const double fraudRate = (totalRows > 0) ? (100.0 * static_cast<double>(fraudRows) / static_cast<double>(totalRows)) : 0.0;

    if (lblMlDatasetRows_) lblMlDatasetRows_->setText(QString::number(totalRows));
    if (lblMlNormalRows_)  lblMlNormalRows_->setText(QString::number(normalRows));
    if (lblMlFraudRows_)   lblMlFraudRows_->setText(QString::number(fraudRows));
    if (lblMlFraudRate_)   lblMlFraudRate_->setText(QString("%1%").arg(fraudRate, 0, 'f', 2));

    if (lblMlEq1_) {
        lblMlEq1_->setText(
            QString("z = %1 + (%2 · amount) + (%3 · velocity_count) + (%4 · geo_distance_km) + (%5 · is_device_risk)")
                .arg(state_.mlBias(), 0, 'f', 4)
                .arg(state_.mlWeightAt(0), 0, 'f', 4)
                .arg(state_.mlWeightAt(1), 0, 'f', 4)
                .arg(state_.mlWeightAt(2), 0, 'f', 4)
                .arg(state_.mlWeightAt(3), 0, 'f', 4));
    }
    if (lblMlWAmount_)     lblMlWAmount_->setText(QString("w = %1").arg(state_.mlWeightAt(0), 0, 'f', 4));
    if (lblMlWVelocity_)   lblMlWVelocity_->setText(QString("w = %1").arg(state_.mlWeightAt(1), 0, 'f', 4));
    if (lblMlWDistance_)   lblMlWDistance_->setText(QString("w = %1").arg(state_.mlWeightAt(2), 0, 'f', 4));
    if (lblMlWDeviceRisk_) lblMlWDeviceRisk_->setText(QString("w = %1").arg(state_.mlWeightAt(3), 0, 'f', 4));
    updateMlSimulator();
}

void MainWindow::updateMlSimulator() {
    if (!sldSimAmount_ || !sldSimVelocity_ || !sldSimDistance_ || !swSimDevice_ || !mlSimGauge_) return;
    const double amt = static_cast<double>(sldSimAmount_->value());
    const int vel = sldSimVelocity_->value();
    const double dist = static_cast<double>(sldSimDistance_->value());
    const bool dev = swSimDevice_->isChecked();

    if (lblSimAmountVal_)   lblSimAmountVal_->setText(QString("$%1").arg(amt, 0, 'f', 0));
    if (lblSimVelocityVal_) lblSimVelocityVal_->setText(QString("%1 tx").arg(vel));
    if (lblSimDistanceVal_) lblSimDistanceVal_->setText(QString("%1 km").arg(dist, 0, 'f', 0));

    const double z = state_.mlBias()
        + state_.mlWeightAt(0) * amt
        + state_.mlWeightAt(1) * static_cast<double>(vel)
        + state_.mlWeightAt(2) * dist
        + state_.mlWeightAt(3) * (dev ? 1.0 : 0.0);
    const double prob = 1.0 / (1.0 + std::exp(-z));
    const double mlScore = prob * 100.0;

    if (lblSimFormulaVal_) {
        lblSimFormulaVal_->setText(QString("z = %1   |   P(fraud) = %2%")
                                       .arg(z, 0, 'f', 3)
                                       .arg(mlScore, 0, 'f', 2));
    }
    const QString tag = (prob >= state_.mlOptimalThreshold()) ? "HIGH ML RISK"
                      : (mlScore >= 50.0 ? "ELEVATED" : "LOW ML RISK");
    mlSimGauge_->setScore(mlScore, tag);
}

void MainWindow::triggerTrainModel(bool silent) {
    if (!mlTrainProcess_) return;
    if (mlTrainProcess_->state() != QProcess::NotRunning) {
        mlRetrainPending_ = true;
        if (!silent) mlSilentTrain_ = false;
        return;
    }

    const QString rootDir = state_.projectRootPath();
    const QString scriptPath = QDir(rootDir).filePath("python/train_model.py");
    if (!QFile::exists(scriptPath)) {
        if (!silent) {
            QMessageBox::warning(this, "ML Training", "Không tìm thấy python/train_model.py");
        }
        return;
    }

    mlSilentTrain_ = silent;
    if (btnRetrainMl_) btnRetrainMl_->setEnabled(false);
    if (lblMlTrainStatus_) {
        lblMlTrainStatus_->setText("Đang chạy python/train_model.py...");
        lblMlTrainStatus_->setStyleSheet("color: #F59E0B; font-size: 11px;");
    }

    QString pythonExe = "C:/Program Files/Python313/python.exe";
    if (!QFile::exists(pythonExe)) {
        pythonExe = "python";
    }
    mlTrainProcess_->setWorkingDirectory(rootDir);
    mlTrainProcess_->start(pythonExe, {scriptPath});
}
