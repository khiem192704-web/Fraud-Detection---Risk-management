# Graph Report - Fraud-Detection---Risk-management  (2026-12-07)

## Corpus Check
- Corpus is ~30,069 words - fits in a single context window. You may not need a graph.

## Summary
- 1576 nodes · 2835 edges · 73 communities (64 shown, 9 thin omitted)
- Extraction: 96% EXTRACTED · 4% INFERRED · 0% AMBIGUOUS · INFERRED: 120 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- Qt6 MainWindow & Charts
- Common Headers & Stdlib
- Payment Types & Methods
- Transaction Domain Model
- Transaction Service BLL
- Admin Auth Service
- GUI Backend State
- Custom Deque & VelocityRule
- Merchant Domain Model
- Python ML Training Pipeline
- Transaction DAL Persistence
- Customer Domain Model
- Account DAL Persistence
- RiskAssessment Domain Model
- Blacklist Fraud Rule
- Account Record & Actions
- Native ML Predictor
- Qt6 Table & Dialog Layouts
- Device Domain Model
- Account Domain Model
- Qt6 Login Dialog
- C++ Feature Extractor
- Transaction Implementation
- Custom Neon Chart Widgets
- Bilingual I18n Singleton
- FraudAlert Domain Model
- Location & Haversine Distance
- Merchant Implementation
- Custom Vector Data Structure
- Customer DAL Persistence
- Account Implementation
- Customer Implementation
- RiskAssessment Implementation
- Merchant Risk Tiers
- High Amount Fraud Rule
- Demo Scenarios & Rule Toggles
- Device Implementation
- RiskPolicy & Thresholds
- Decision Engine Core
- Risk Engine Core
- Customer Record & DAL
- Device Risk Fraud Rule
- Transaction Row Records
- CustomerDAL Implementation
- Transaction Result DTO
- Merchant Category Enums
- Transaction Status Enums
- Neon Theme Styling
- Qt6 Painter & Layout
- IFraudRule Base Interface
- Location Implementation
- Fraud Rule Categories
- Transaction Type Enums
- Review Queue Item DTO
- FraudAlert Implementation
- Customer Risk Tiers
- Risk Level Enums
- Domain Timestamp Accessors
- Fraud Alert Record DTO
- ML Weights Record DTO
- Rule Toggle Record DTO
- MainWindow Page Builders
- Architecture Unit Tests
- Rule Console Runner
- Account Status Enums
- Blacklist Item Record
- Dashboard Refresh & I18n
- Accounts Data Store
- Admin Credentials Store
- Global Blacklist Store
- Customers Data Store

## God Nodes (most connected - your core abstractions)
1. `MainWindow` - 196 edges
2. `Transaction` - 129 edges
3. `Customer` - 77 edges
4. `Merchant` - 71 edges
5. `Account` - 65 edges
6. `RiskAssessment` - 63 edges
7. `PaymentMethod` - 52 edges
8. `GuiBackendState` - 52 edges
9. `Device` - 47 edges
10. `Location` - 47 edges

## Surprising Connections (you probably didn't know these)
- `ConsoleUI::runAdminManagement()` --references--> `AuthService`  [INFERRED]
  sources/ui/ConsoleUI.cpp → include/bll/AuthService.h
- `AccountDAL::loadFromFile()` --calls--> `Timestamp`  [INFERRED]
  sources/dal/AccountDAL.cpp → include/core/common/Types.h
- `TransactionDAL::loadFromDisk()` --calls--> `Timestamp`  [INFERRED]
  sources/dal/TransactionDAL.cpp → include/core/common/Types.h
- `AccountDAL::freezeAccount()` --references--> `Account`  [INFERRED]
  sources/dal/AccountDAL.cpp → include/core/models/Account.h
- `AccountDAL::unfreezeAccount()` --references--> `Account`  [INFERRED]
  sources/dal/AccountDAL.cpp → include/core/models/Account.h

## Import Cycles
- None detected.

## Communities (73 total, 9 thin omitted)

### Community 0 - "Qt6 MainWindow & Charts"
Cohesion: 0.02
Nodes (92): MainWindow, actLogout_, alertsListLayout_, authService_, bellBtn_, btnAbout_, btnAddBlacklist_, btnAddCust_ (+84 more)

### Community 1 - "Common Headers & Stdlib"
Cohesion: 0.06
Nodes (15): BlacklistRule, AdminUserRecord, department, fullName, lastLogin, password, role, username (+7 more)

### Community 2 - "Payment Types & Methods"
Cohesion: 0.05
Nodes (38): PaymentType, BANK_TRANSFER, CARD, CASH, CRYPTO, E_WALLET, PaymentMethod, billing_country (+30 more)

### Community 3 - "Transaction Domain Model"
Cohesion: 0.04
Nodes (20): Transaction, accountid, amount, created_at, currency, customerid, device, ip_address (+12 more)

### Community 4 - "Transaction Service BLL"
Cohesion: 0.07
Nodes (22): TransactionService, account_dal, customer_dal, decision_engine, review_queue, risk_engine, transaction_history, PriorityQueue (+14 more)

### Community 5 - "Admin Auth Service"
Cohesion: 0.07
Nodes (25): AdminUser, department, fullName, lastLogin, password, role, username, AuthService (+17 more)

### Community 6 - "GUI Backend State"
Cohesion: 0.09
Nodes (19): GuiBackendState, accounts, alertCounter, blacklistCards, blacklistIps, countApproved, countBlocked, countReview (+11 more)

### Community 7 - "Custom Deque & VelocityRule"
Cohesion: 0.07
Nodes (17): Deque, capacity, count, data, frontIndex, VelocityRule, max_transactions, risk_contribution (+9 more)

### Community 8 - "Merchant Domain Model"
Cohesion: 0.05
Nodes (10): Merchant, baseline_risk_score, category, created_at, location, mcc, merchant_id, name (+2 more)

### Community 9 - "Python ML Training Pipeline"
Cohesion: 0.08
Nodes (7): BaseFraudModel, DataLoader, FraudModelEvaluator, LogisticRegressionFraudModel, main(), ModelExporter, RandomForestFraudModel

### Community 10 - "Transaction DAL Persistence"
Cohesion: 0.10
Nodes (13): TransactionDAL, file_path, transactions, TransactionDAL::add(), TransactionDAL::findByAccountId(), TransactionDAL::findByCustomerId(), TransactionDAL::findById(), TransactionDAL::getAll() (+5 more)

### Community 11 - "Customer Domain Model"
Cohesion: 0.06
Nodes (11): Customer, baseline_risk_score, customer_id, email, fullname, home_location, is_kyc_verified, linked_account_ids (+3 more)

### Community 12 - "Account DAL Persistence"
Cohesion: 0.11
Nodes (16): AccountDAL, accounts, file_path, AccountDAL::AccountDAL(), AccountDAL::clear(), AccountDAL::count(), AccountDAL::deleteById(), AccountDAL::freezeAccount() (+8 more)

### Community 13 - "RiskAssessment Domain Model"
Cohesion: 0.06
Nodes (11): RiskAssessment, alerts, assessment_id, combined_score, decision, evaluated_at, ml_score, reasons (+3 more)

### Community 14 - "Blacklist Fraud Rule"
Cohesion: 0.12
Nodes (14): BlacklistRule, blacklisted_accounts, blacklisted_ips, risk_contribution, BlacklistRule::addBlacklistedAccount(), BlacklistRule::addBlacklistedIP(), BlacklistRule::appendBlacklistToFile(), BlacklistRule::evaluate() (+6 more)

### Community 15 - "Account Record & Actions"
Cohesion: 0.13
Nodes (19): AccountRecord, accountId, balance, currency, customerId, status, MainWindow::handleAccountDeposit(), MainWindow::handleAccountFreeze() (+11 more)

### Community 16 - "Native ML Predictor"
Cohesion: 0.10
Nodes (15): NativeMLPredictor, bias, feature_names, model_name, model_version, ready, weights, NativeMLPredictor::getModelName() (+7 more)

### Community 17 - "Qt6 Table & Dialog Layouts"
Cohesion: 0.09
Nodes (13): clearLayout(), MainWindow::handleRecentTableClicked(), MainWindow::handleReviewRowSelected(), MainWindow::handleRuleToggled(), MainWindow::refreshBlacklistTables(), MainWindow::refreshLinkedAccountsTable(), MainWindow::refreshPriorityAlerts(), MainWindow::refreshRecentTable() (+5 more)

### Community 18 - "Device Domain Model"
Cohesion: 0.08
Nodes (9): Device, device_fingerprint, device_id, ip_address, is_hacker, is_virtual, location, Transaction::GetDevice() (+1 more)

### Community 19 - "Account Domain Model"
Cohesion: 0.07
Nodes (7): Account, account_id, balance, created_at, currency, customer_id, status

### Community 20 - "Qt6 Login Dialog"
Cohesion: 0.09
Nodes (15): LoginDialog, authService_, btnExit_, btnLangLogin_, btnLogin_, lblError_, lblPassword_, lblRoleDesc_ (+7 more)

### Community 21 - "C++ Feature Extractor"
Cohesion: 0.12
Nodes (11): FeatureExtractor, sliding_window, window_duration, FeatureExtractor::extract(), FeatureExtractor::extractAmount(), FeatureExtractor::extractDeviceRisk(), FeatureExtractor::extractGeoDistance(), FeatureExtractor::extractVelocity() (+3 more)

### Community 22 - "Transaction Implementation"
Cohesion: 0.14
Nodes (20): Transaction::approve(), Transaction::challenge(), Transaction::chargeback(), Transaction::dispute(), Transaction::GetAccountID(), Transaction::GetAmount(), Transaction::GetCurrency(), Transaction::GetCustomerID() (+12 more)

### Community 23 - "Custom Neon Chart Widgets"
Cohesion: 0.11
Nodes (9): paintEvent(), Seg, color, val, setCenterSubLabel(), setData(), setLegendLabels(), setLineColor() (+1 more)

### Community 24 - "Bilingual I18n Singleton"
Cohesion: 0.12
Nodes (9): I18n, en_, lang_, vi_, Language, ENGLISH, VIETNAMESE, MainWindow::handleDaysFilterChanged() (+1 more)

### Community 25 - "FraudAlert Domain Model"
Cohesion: 0.09
Nodes (10): FraudAlert, alert_id, category, reason, rule_id, rule_name, score_contribution, severity (+2 more)

### Community 26 - "Location & Haversine Distance"
Cohesion: 0.10
Nodes (10): Location, city, country, latitude, longitude, Customer::getHomeLocation(), Customer::setHomeLocation(), Location::distanceTo() (+2 more)

### Community 27 - "Merchant Implementation"
Cohesion: 0.12
Nodes (20): Merchant::activate(), Merchant::blacklist(), Merchant::getBaselineRiskScore(), Merchant::getCategoryDescription(), Merchant::getLocation(), Merchant::getMcc(), Merchant::getMerchantId(), Merchant::getName() (+12 more)

### Community 28 - "Custom Vector Data Structure"
Cohesion: 0.14
Nodes (4): Vector, capacity_, data, size_

### Community 29 - "Customer DAL Persistence"
Cohesion: 0.14
Nodes (3): CustomerDAL, customers, file_path

### Community 30 - "Account Implementation"
Cohesion: 0.13
Nodes (17): Account::close(), Account::deposit(), Account::freeze(), Account::getAccountId(), Account::getBalance(), Account::getCurrency(), Account::getCustomerId(), Account::hasSufficientBalance() (+9 more)

### Community 31 - "Customer Implementation"
Cohesion: 0.18
Nodes (16): Customer::addLinkedAccount(), Customer::addTrustedDevice(), Customer::getBaselineRiskScore(), Customer::getCustomerId(), Customer::getEmail(), Customer::getFullName(), Customer::getLinkedAccountIds(), Customer::getPhoneNumber() (+8 more)

### Community 32 - "RiskAssessment Implementation"
Cohesion: 0.15
Nodes (16): RiskAssessment::addAlert(), RiskAssessment::addReason(), RiskAssessment::getAlerts(), RiskAssessment::getAssessmentId(), RiskAssessment::getCombinedScore(), RiskAssessment::getEvaluatedAt(), RiskAssessment::getMlScore(), RiskAssessment::getReasons() (+8 more)

### Community 33 - "Merchant Risk Tiers"
Cohesion: 0.12
Nodes (14): MerchantRiskTier, BLACKLISTED, ELEVATED, STANDARD, SUSPICIOUS, TRUSTED, MerchantStatus, ACTIVE (+6 more)

### Community 34 - "High Amount Fraud Rule"
Cohesion: 0.18
Nodes (9): HighAmountRule, max_amount_threshold, multiplier_threshold, risk_contribution, HighAmountRule::evaluate(), HighAmountRule::getCategory(), HighAmountRule::getId(), HighAmountRule::getName() (+1 more)

### Community 35 - "Demo Scenarios & Rule Toggles"
Cohesion: 0.14
Nodes (10): configureNeonTable(), MainWindow::createBlacklistPage(), MainWindow::createBottomScenarioBar(), MainWindow::createDashboardPage(), MainWindow::createMlDatasetPage(), MainWindow::createRightPanel(), MainWindow::createRiskEnginePage(), MainWindow::createSidebar() (+2 more)

### Community 36 - "Device Implementation"
Cohesion: 0.17
Nodes (15): Device::Device(), Device::GetDevice_Fingerprint(), Device::GetDevice_ID(), Device::GetIP_Address(), Device::GetIs_Hacker(), Device::GetIs_Virtual(), Device::GetLocation(), Device::is_Safe() (+7 more)

### Community 37 - "RiskPolicy & Thresholds"
Cohesion: 0.14
Nodes (14): RiskPolicy, threshold_high, threshold_low, threshold_medium, threshold_very_low, weight_ml, weight_profile, weight_rules (+6 more)

### Community 38 - "Decision Engine Core"
Cohesion: 0.18
Nodes (11): DecisionEngine, policy, DecisionPolicy, approve_max_score, challenge_max_score, review_max_score, DecisionEngine::checkEmergencyBlock(), DecisionEngine::decide() (+3 more)

### Community 39 - "Risk Engine Core"
Cohesion: 0.14
Nodes (6): RiskEngine, feature_extractor, ml_predictor, policy, rules, RiskEngine::assessRisk()

### Community 40 - "Customer Record & DAL"
Cohesion: 0.15
Nodes (10): CustomerRecord, city, customerId, email, fullName, kycVerified, phone, riskTier (+2 more)

### Community 41 - "Device Risk Fraud Rule"
Cohesion: 0.22
Nodes (7): DeviceRiskRule, risk_contribution, DeviceRiskRule::evaluate(), DeviceRiskRule::getCategory(), DeviceRiskRule::getId(), DeviceRiskRule::getName(), DeviceRiskRule::getRiskContribution()

### Community 42 - "Transaction Row Records"
Cohesion: 0.13
Nodes (15): TransactionRowRecord, amount, customerId, customerName, decision, deviceRisk, location, mlProbability (+7 more)

### Community 43 - "CustomerDAL Implementation"
Cohesion: 0.19
Nodes (10): CustomerDAL::clear(), CustomerDAL::count(), CustomerDAL::CustomerDAL(), CustomerDAL::deleteById(), CustomerDAL::getAll(), CustomerDAL::getById(), CustomerDAL::insert(), CustomerDAL::loadFromFile() (+2 more)

### Community 44 - "Transaction Result DTO"
Cohesion: 0.15
Nodes (11): TransactionResult, action, assessment, message, success, DecisionAction, APPROVE, BLOCK (+3 more)

### Community 45 - "Merchant Category Enums"
Cohesion: 0.15
Nodes (13): MerchantCategory, CRYPTO, ELECTRONICS, ENTERTAINMENT, FINANCIAL_SERVICES, GAMBLING, GROCERY, OTHER (+5 more)

### Community 46 - "Transaction Status Enums"
Cohesion: 0.15
Nodes (12): TransactionStatus, APPROVED, BLOCKED, DISPUTED, FAILED, PENDING, REFUNDED_FRAUD, SUCCESS (+4 more)

### Community 47 - "Neon Theme Styling"
Cohesion: 0.21
Nodes (3): applyNeonGlow(), decisionColor(), loadNeonStyleSheet()

### Community 48 - "Qt6 Painter & Layout"
Cohesion: 0.15
Nodes (5): LoginDialog::handleLanguageToggle(), LoginDialog::handleLoginClicked(), LoginDialog::LoginDialog(), LoginDialog::retranslateUi(), LoginDialog::setupUi()

### Community 49 - "IFraudRule Base Interface"
Cohesion: 0.21
Nodes (3): IFraudRule, is_enabled, TransactionService::addRule()

### Community 50 - "Location Implementation"
Cohesion: 0.24
Nodes (10): Location::getCity(), Location::getCountry(), Location::getLatitude(), Location::getLongitude(), Location::isValid(), Location::Location(), Location::setCity(), Location::setCoordinates() (+2 more)

### Community 51 - "Fraud Rule Categories"
Cohesion: 0.18
Nodes (11): FraudRuleCategory, ABNORMAL_BEHAVIOR, BLACKLIST_MATCH, CARD_TESTING, RAPID_TRANSACTIONS, STOLEN_ACCOUNT, STRANGE_LOCATION, SUSPICIOUS_DEVICE (+3 more)

### Community 52 - "Transaction Type Enums"
Cohesion: 0.18
Nodes (9): TransactionType, BUY, PAY_BILL, REFUND, TOPUP, TRANSFER, WITHDRAW, Transaction::GetType() (+1 more)

### Community 53 - "Review Queue Item DTO"
Cohesion: 0.18
Nodes (11): ReviewQueueItem, amount, customerId, detailLog, mlScore, primaryReason, profileScore, recommendedAction (+3 more)

### Community 54 - "FraudAlert Implementation"
Cohesion: 0.29
Nodes (9): FraudAlert::FraudAlert(), FraudAlert::getAlertId(), FraudAlert::getReason(), FraudAlert::getRiskContribution(), FraudAlert::getRuleId(), FraudAlert::getRuleName(), FraudAlert::getTransactionId(), FraudAlert::isCritical() (+1 more)

### Community 55 - "Customer Risk Tiers"
Cohesion: 0.22
Nodes (9): CustomerRiskTier, BANNED, ESTABLISHED, NEW, SUSPICIOUS, TRUSTED, Customer::Customer(), Customer::getRiskTier() (+1 more)

### Community 57 - "Risk Level Enums"
Cohesion: 0.25
Nodes (8): RiskLevel, CRITICAL, HIGH, LOW, MEDIUM, VERY_LOW, FraudAlert::getSeverity(), RiskAssessment::getRiskLevel()

### Community 58 - "Domain Timestamp Accessors"
Cohesion: 0.25
Nodes (7): Timestamp, Account::getCreatedAt(), FraudAlert::getTriggeredAt(), Merchant::getCreatedAt(), Transaction::GetCreated_At(), Transaction::GetTimestamp(), Transaction::GetUpdated_At()

### Community 59 - "Fraud Alert Record DTO"
Cohesion: 0.25
Nodes (8): FraudAlertRecord, alertId, details, ruleName, score, severity, timeStr, title

### Community 60 - "ML Weights Record DTO"
Cohesion: 0.25
Nodes (8): MLWeightsRecord, bias, loadedFromFile, modelPath, wAmount, wDeviceRisk, wDistance, wVelocity

### Community 61 - "Rule Toggle Record DTO"
Cohesion: 0.25
Nodes (8): RuleToggleRecord, descEn, descVi, displayName, enabled, ruleCode, ruleKey, weightPoints

### Community 65 - "Rule Console Runner"
Cohesion: 0.38
Nodes (4): main(), printFail(), printHeader(), printPass()

### Community 66 - "Account Status Enums"
Cohesion: 0.33
Nodes (6): AccountStatus, ACTIVE, CLOSED, FROZEN, Account::Account(), Account::getStatus()

### Community 67 - "Blacklist Item Record"
Cohesion: 0.50
Nodes (4): BlacklistItemRecord, status, type, value

## Knowledge Gaps
- **413 isolated node(s):** `data`, `capacity`, `frontIndex`, `count`, `heap` (+408 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 789 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **9 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `Transaction` connect `Transaction Domain Model` to `Common Headers & Stdlib`, `Payment Types & Methods`, `Transaction Service BLL`, `Custom Deque & VelocityRule`, `Merchant Domain Model`, `Transaction DAL Persistence`, `Blacklist Fraud Rule`, `Device Domain Model`, `C++ Feature Extractor`, `Transaction Implementation`, `Location & Haversine Distance`, `High Amount Fraud Rule`, `Decision Engine Core`, `Risk Engine Core`, `Device Risk Fraud Rule`, `Transaction Status Enums`, `Transaction Type Enums`, `Domain Timestamp Accessors`, `Rule Console Runner`?**
  _High betweenness centrality (0.224) - this node is a cross-community bridge._
- **Are the 5 inferred relationships involving `Customer` (e.g. with `.addAndSaveAccount()` and `.updateAndSaveCustomer()`) actually correct?**
  _`Customer` has 5 INFERRED edges - model-reasoned connections that need verification._
- **What connects `data`, `capacity`, `frontIndex` to the rest of the system?**
  _413 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Qt6 MainWindow & Charts` be split into smaller, more focused modules?**
  _Cohesion score 0.01652892561983471 - nodes in this community are weakly interconnected._
- **Why does `GuiBackendState` connect `GUI Backend State` to `Qt6 MainWindow & Charts`, `Common Headers & Stdlib`, `Blacklist Item Record`, `Transaction Service BLL`, `Customer Record & DAL`, `Transaction Row Records`, `Account Record & Actions`, `Review Queue Item DTO`, `Custom Neon Chart Widgets`, `Fraud Alert Record DTO`, `ML Weights Record DTO`, `Rule Toggle Record DTO`?**
  _High betweenness centrality (0.162) - this node is a cross-community bridge._
- **Are the 7 inferred relationships involving `Account` (e.g. with `.runDemoScenario()` and `.updateAndSaveAccount()`) actually correct?**
  _`Account` has 7 INFERRED edges - model-reasoned connections that need verification._
- **Should `Common Headers & Stdlib` be split into smaller, more focused modules?**
  _Cohesion score 0.06198198198198198 - nodes in this community are weakly interconnected._