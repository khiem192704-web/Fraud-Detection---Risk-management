#ifndef EPFD_UI_MAINWINDOW_H
#define EPFD_UI_MAINWINDOW_H

#include "ui/BackendBridge.h"
#include "ui/CustomWidgets.h"
#include "ui/I18n.h"

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileSystemWatcher>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QProcess>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVector>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(GuiAuthAdapter* authService, QWidget* parent = nullptr);
    ~MainWindow() override = default;

signals:
    void logoutRequested();

private slots:
    void handleSearchChanged(const QString& text);
    void handleRecentTableClicked(int row, int col);
    void handleRunDemoScenario(int scenarioId);
    void handleRuleToggled(const QString& ruleKey, bool enabled);
    void handleDaysFilterChanged(int index);

    // Trang 1: Khách hàng & Tài khoản
    void handleCustomerSelected();
    void handleAddCustomer();
    void handleOpenAccount();
    void handleToggleKyc();
    void handleChangeRiskTier();
    void handleAccountDeposit();
    void handleAccountWithdraw();
    void handleAccountFreeze();
    void handleAccountUnfreeze();

    // Trang 2: Hàng đợi rà soát
    void handleReviewRowSelected();
    void handleReviewQueueApprove();
    void handleReviewQueueConfirmFraud();
    void refreshReviewQueueTable();

    // Trang 3: Danh sách đen & Cấu hình Luật
    void handleAddBlacklistEntry();
    void handleRemoveBlacklistEntry();
    void handleApplyRulePolicySettings();

    // Trang 4: ML & Dataset
    void handleReloadMlModel();

    // Dialog & Header
    void showAboutDialog();
    void showDemoScenariosDialog();
    void showCustomTxDialog();
    void handleLanguageToggle();
    void retranslateUi();

private:
    void setupUi();
    QWidget* createTopHeader();
    QWidget* createSidebar();
    QWidget* createDashboardPage();
    QWidget* createRightPanel();
    QWidget* createBottomScenarioBar();
    QWidget* createTransactionManagementPage();
    QWidget* createRiskEnginePage();
    QWidget* createBlacklistPage();
    QWidget* createMlDatasetPage();

    void refreshDashboardWidgets();
    void refreshRecentTable();
    void refreshPriorityAlerts();
    void refreshCustomersTable();
    void refreshLinkedAccountsTable(const QString& customerId);
    void refreshBlacklistTables();
    void refreshMlDatasetPage();
    void promptOtpIfChallenge(TransactionRowRecord& tx);
    void refreshMlPage();
    void triggerTrainModel(bool silent = false);
    QString selectedCustomerId() const;
    QString selectedAccountId() const;

    GuiAuthAdapter* authService_ = nullptr;
    GuiBackendState state_;

    // Header
    QLabel* lblAppSub_           = nullptr;
    QLineEdit* txtSearch_        = nullptr;
    QPushButton* btnAbout_       = nullptr;
    QPushButton* btnLang_        = nullptr;
    QPushButton* bellBtn_        = nullptr;
    QLabel* lblEngineStatus_     = nullptr;
    QToolButton* btnAdminProfile_= nullptr;
    QAction* actLogout_          = nullptr;

    // Sidebar & Stack
    QButtonGroup* navGroup_      = nullptr;
    QPushButton* navDashboard_   = nullptr;
    QPushButton* navCustomers_   = nullptr;
    QPushButton* navRiskEngine_  = nullptr;
    QPushButton* navBlacklist_   = nullptr;
    QPushButton* navMlData_      = nullptr;
    QPushButton* navDemoBtn_     = nullptr;
    QStackedWidget* mainStack_   = nullptr;

    // Page 0 — Dashboard
    QLabel* lblPipe1Title_       = nullptr;
    QLabel* lblPipe1Desc_        = nullptr;
    QLabel* lblPipe2Title_       = nullptr;
    QLabel* lblPipe2Desc_        = nullptr;
    QLabel* lblPipe3Title_       = nullptr;

    QLabel* lblKpiTotalTitle_    = nullptr;
    QLabel* lblKpiApproveTitle_  = nullptr;
    QLabel* lblKpiReviewTitle_   = nullptr;
    QLabel* lblKpiBlockTitle_    = nullptr;
    QLabel* lblKpiTotalVal_      = nullptr;
    QLabel* lblKpiApproveVal_    = nullptr;
    QLabel* lblKpiReviewVal_     = nullptr;
    QLabel* lblKpiBlockVal_      = nullptr;
    SparklineWidget* sparkTotal_   = nullptr;
    SparklineWidget* sparkApprove_ = nullptr;
    SparklineWidget* sparkReview_  = nullptr;
    SparklineWidget* sparkBlock_   = nullptr;

    QLabel* lblTrendTitle_       = nullptr;
    QLabel* lblDonutTitle_       = nullptr;
    QPushButton* btnLivePulse_   = nullptr;
    QComboBox* cmbDays_          = nullptr;
    QPushButton* btnLivePulse_   = nullptr;
    TrendChartWidget* trendChart_= nullptr;
    DonutChartWidget* donutChart_= nullptr;
    QLabel* lblLegendApprove_    = nullptr;
    QLabel* lblLegendReview_     = nullptr;
    QLabel* lblLegendBlock_      = nullptr;

    QLabel* lblRecentTitle_      = nullptr;
    QLabel* lblRecentHint_       = nullptr;
    QPushButton* btnLiveStream_  = nullptr;
    QTimer* liveStreamTimer_     = nullptr;
    QTableWidget* tableRecent_   = nullptr;
    QFrame* recentEmptyBox_      = nullptr;
    QLabel* lblRecentEmpty_      = nullptr;
    QPushButton* btnClearFilter_ = nullptr;

    QLabel* lblScenTitle_        = nullptr;
    QPushButton* btnScen1_       = nullptr;
    QPushButton* btnScen2_       = nullptr;
    QPushButton* btnScen3_       = nullptr;
    QPushButton* btnCustomTx_    = nullptr;

    // Right Panel
    QLabel* lblAlertsTitle_      = nullptr;
    QPushButton* btnViewAllAlerts_= nullptr;
    QVBoxLayout* alertsListLayout_= nullptr;
    QLabel* lblRulesTitle_       = nullptr;
    QVector<QLabel*> ruleDescLabels_;
    QLabel* lblMlPanelTitle_     = nullptr;
    QLabel* lblMlLoadedBadge_    = nullptr;

    // Page 1 — Customers & Accounts
    QLabel* lblP1Title_          = nullptr;
    QLabel* lblP1CustHeader_     = nullptr;
    QLabel* lblP1AcctHeader_     = nullptr;
    QPushButton* btnAddCust_     = nullptr;
    QPushButton* btnOpenAcct_    = nullptr;
    QPushButton* btnToggleKyc_   = nullptr;
    QPushButton* btnChangeTier_  = nullptr;
    QPushButton* btnDeposit_     = nullptr;
    QPushButton* btnWithdraw_    = nullptr;
    QPushButton* btnFreeze_      = nullptr;
    QPushButton* btnUnfreeze_    = nullptr;
    QTableWidget* tableCustomers_              = nullptr;
    QTableWidget* tableCustomerLinkedAccounts_ = nullptr;

    // Page 2 — Risk Engine & Priority Queue
    QLabel* lblP2Title_          = nullptr;
    QLabel* lblP2Sub_            = nullptr;
    QLabel* lblQueueCount_       = nullptr;
    QLabel* lblP2DetailTitle_    = nullptr;
    QPushButton* btnOverrideOk_  = nullptr;
    QPushButton* btnConfirmFraud_= nullptr;
    QPushButton* btnRefreshQueue_= nullptr;
    QTableWidget* tableReviewQueue_ = nullptr;
    QTextEdit* txtReviewDetail_     = nullptr;
    RiskGaugeWidget* reviewGauge_   = nullptr;
    NeonScoreBar* barRuleScore_     = nullptr;
    NeonScoreBar* barMlScore_       = nullptr;
    NeonScoreBar* barProfileScore_  = nullptr;

    // Page 3 — Blacklist & Rule Policy
    QLabel* lblP3Title_          = nullptr;
    QLabel* lblP3Sub_            = nullptr;
    QComboBox* cmbBlacklistType_ = nullptr;
    QLineEdit* txtBlacklistValue_= nullptr;
    QPushButton* btnAddBlacklist_= nullptr;
    QPushButton* btnRemoveBlacklist_ = nullptr;
    QLabel* lblBlIpHeader_       = nullptr;
    QLabel* lblBlCardHeader_     = nullptr;
    QLabel* lblBlAccHeader_      = nullptr;
    QTableWidget* tableBlacklistIp_   = nullptr;
    QTableWidget* tableBlacklistCard_ = nullptr;
    QTableWidget* tableBlacklistAcc_  = nullptr;

    QSpinBox* spnVelMax_         = nullptr;
    QSpinBox* spnVelWin_         = nullptr;
    QDoubleSpinBox* spnHighAmt_  = nullptr;
    QDoubleSpinBox* spnHighMult_ = nullptr;
    QDoubleSpinBox* spnWRules_   = nullptr;
    QDoubleSpinBox* spnWMl_      = nullptr;
    QDoubleSpinBox* spnWProfile_ = nullptr;
    QLabel* lblP3VelTitle_       = nullptr;
    QLabel* lblP3AmtTitle_       = nullptr;
    QLabel* lblP3WTitle_         = nullptr;
    QPushButton* btnApplyRules_  = nullptr;

    // Page 4 — ML & Dataset
    QLabel* lblP4Title_          = nullptr;
    QLabel* lblP4Sub_            = nullptr;
    QLabel* lblMlEq1_            = nullptr;
    QLabel* lblMlThreshVal_      = nullptr;
    QLabel* lblDsTotalVal_       = nullptr;
    QLabel* lblDsNormalVal_      = nullptr;
    QLabel* lblDsFraudVal_       = nullptr;
    QLabel* lblDsRateVal_        = nullptr;
    QLabel* lblMlThreshold_      = nullptr;
    QLabel* lblMlDatasetRows_    = nullptr;
    QLabel* lblMlNormalRows_     = nullptr;
    QLabel* lblMlFraudRows_      = nullptr;
    QLabel* lblMlFraudRate_      = nullptr;
    QLabel* lblMlWAmount_        = nullptr;
    QLabel* lblMlWVelocity_      = nullptr;
    QLabel* lblMlWDistance_      = nullptr;
    QLabel* lblMlWDeviceRisk_    = nullptr;
    QLabel* lblMlTrainStatus_    = nullptr;
    QPushButton* btnReloadMl_    = nullptr;
    QPushButton* btnRetrainMl_   = nullptr;
    QProcess* mlTrainProcess_    = nullptr;
    bool mlRetrainPending_       = false;
    bool mlSilentTrain_          = false;
    QFileSystemWatcher* csvWatcher_ = nullptr;
    QVector<QLabel*> mlFeatWeightLabels_;

    // Page 4 — Interactive ML Simulator
    QSlider* sldSimAmount_          = nullptr;
    QSlider* sldSimVelocity_        = nullptr;
    QSlider* sldSimDistance_        = nullptr;
    NeonToggleSwitch* swSimDevice_  = nullptr;
    QLabel* lblSimAmountVal_        = nullptr;
    QLabel* lblSimVelocityVal_      = nullptr;
    QLabel* lblSimDistanceVal_      = nullptr;
    QLabel* lblSimFormulaVal_       = nullptr;
    RiskGaugeWidget* mlSimGauge_    = nullptr;
    void updateMlSimulator();
};

#endif // EPFD_UI_MAINWINDOW_H
