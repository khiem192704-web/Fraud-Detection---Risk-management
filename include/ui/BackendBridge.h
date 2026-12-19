#ifndef EPFD_UI_BACKENDBRIDGE_H
#define EPFD_UI_BACKENDBRIDGE_H

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMap>
#include <QPair>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QVector>
#include <algorithm>
#include <cmath>
#include "bll/AuthService.h"
#include "bll/TransactionService.h"
#include "dal/CustomerDAL.h"
#include "dal/AccountDAL.h"
#include "dal/TransactionDAL.h"
#include "engine/rules/BlacklistRule.h"
#include "engine/rules/VelocityRule.h"
#include "engine/rules/HighAmountRule.h"
#include "engine/rules/DeviceRiskRule.h"
#include "core/common/Types.h"

inline QString resolveEpfdDataDir() {
    const QStringList candidateDirs = {
        QDir::current().filePath("data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../data")
    };
    for (const QString& dirPath : candidateDirs) {
        QDir dir(dirPath);
        if (dir.exists()) {
            return dir.absolutePath();
        }
    }
    return QDir::current().filePath("data");
}

inline QString resolveEpfdDataPath(const QString& filename) {
    return QDir(resolveEpfdDataDir()).filePath(filename);
}

struct AdminUserRecord {
    QString username;
    QString password;
    QString fullName;
    QString role;
    QString department;
    QString lastLogin;
};

struct TransactionRowRecord {
    QString txId;
    QString timestamp;
    QString customerId;
    QString customerName;
    QString accountId;
    QString location;
    QString deviceIp;
    QString cardNumber;
    double amount = 0.0;
    int velocity60s = 1;
    bool deviceRisk = false;
    double mlProbability = 0.0;
    double ruleScore = 0.0;
    double profileScore = 0.0;
    double riskScore = 0.0;
    QString decision; // APPROVE, CHALLENGE, REVIEW, BLOCK
    QString primaryReason;
    bool otpChallengePending = false;
    bool otpBypassDal = false;
};

struct FraudAlertRecord {
    QString alertId;
    QString ruleName;
    QString timeStr;
    double score = 0.0;
    QString title;
    QString details;
    QString severity; // critical / high
};

struct RuleToggleRecord {
    QString ruleKey;     // VelocityRule, HighAmountRule, BlacklistRule, DeviceRiskRule
    QString ruleCode;    // RULE_001_VELOCITY ...
    QString displayName;
    QString descVi;
    QString descEn;
    int weightPoints = 0;
    bool enabled = true;
};

struct CustomerRecord {
    QString customerId;
    QString fullName;
    QString email;
    QString phone;
    QString city;
    QString riskTier;  // NEW / ESTABLISHED / TRUSTED / SUSPICIOUS / BANNED
    bool kycVerified = false;
};

struct AccountRecord {
    QString accountId;
    QString customerId;
    double balance = 0.0;
    QString currency = "USD";
    QString status = "ACTIVE"; // ACTIVE / FROZEN / CLOSED
};

struct ReviewQueueItem {
    QString txId;
    QString customerId;
    QString deviceIp;
    QString cardNumber;
    double amount = 0.0;
    double riskScore = 0.0;
    double ruleScore = 0.0;
    double mlScore = 0.0;
    double profileScore = 0.0;
    QString primaryReason;
    QString recommendedAction;
    QString detailLog;
};

struct BlacklistItemRecord {
    QString type;   // IP, CARD, or ACC
    QString value;
    QString status; // ACTIVE
};

struct DatasetStatsRecord {
    int totalRows = 0;
    int fraudRows = 0;
    int normalRows = 0;
    double fraudRatePct = 0.0;
};

struct MLWeightsRecord {
    bool loadedFromFile = false;
    QString modelPath = "data/model_weights.json";
    double bias = -3.12;
    double wAmount = 0.00052;
    double wVelocity = 0.68;
    double wDistance = 0.00041;
    double wDeviceRisk = 1.85;
    double optimalThreshold = 0.5;
};

struct WaveBucket {
    QString label;
    int validCount = 0;
    int suspiciousCount = 0;
};

struct CustomTxInput {
    QString customerId;
    QString accountId;
    double amount = 100.0;
    QString city = "Da Nang";
    QString country = "VN";
    double lat = 16.0544;
    double lon = 108.2022;
    QString deviceId = "DEV_CUSTOM";
    QString deviceIp = "14.232.208.10";
    QString cardNumber = "411111******1111";
    QString merchantName = "Custom Merchant";
    bool isVirtual = false;
    bool isHacker = false;
    bool bypassDalCheck = false;
};

class GuiAuthAdapter {
public:
    GuiAuthAdapter() {
        auth_.loadFromDisk(resolveEpfdDataPath("admin.txt").toStdString());
    }

    bool login(const QString& user, const QString& pass) {
        if (auth_.login(user.toStdString(), pass.toStdString())) {
            auth_.saveToDisk(resolveEpfdDataPath("admin.txt").toStdString());
            return true;
        }
        return false;
    }

    void logout() {
        auth_.logout();
    }

    bool isAuthenticated() const { return auth_.isAuthenticated(); }
    QString getSessionUsername() const { return QString::fromStdString(auth_.getCurrentUser().username); }
    QString getSessionFullName() const { return QString::fromStdString(auth_.getCurrentUser().fullName); }
    QString getSessionRole() const { return QString::fromStdString(auth_.getCurrentUser().role); }
    QString getSessionDepartment() const { return QString::fromStdString(auth_.getCurrentUser().department); }
    QString getLastLogin() const { return QString::fromStdString(auth_.getCurrentUser().lastLogin); }

    AuthService& service() { return auth_; }
    const AuthService& service() const { return auth_; }

private:
    AuthService auth_;
};

class GuiBackendState {
public:
    GuiBackendState() : txService_(resolveEpfdDataDir().toStdString()) {
        initRules();
        initCustomersAndAccounts();
        initBlacklist();
        loadTransactionsFromFile();
    }

    TransactionService txService_;
    QVector<RuleToggleRecord> rules;
    QVector<CustomerRecord> customers;
    QVector<AccountRecord> accounts;
    QVector<TransactionRowRecord> recentTransactions;
    QVector<FraudAlertRecord> priorityAlerts;
    QVector<ReviewQueueItem> reviewQueue;
    QVector<BlacklistItemRecord> blacklistIps;
    QVector<BlacklistItemRecord> blacklistCards;
    QVector<BlacklistItemRecord> blacklistAccounts;
    DatasetStatsRecord datasetStats;
    QMap<QDate, QPair<int, int>> dailyCounts; // date -> (valid, suspicious)
    QVector<WaveBucket> waveBuckets;          // 24 sliding buckets cho Live Wave chart

    int countTotalSample = 0;
    int countApproved = 0;
    int countReview = 0;
    int countBlocked = 0;
    int csvTotalRows = 0;
    int csvFraudRows = 0;
    int txCounter = 1;
    int alertCounter = 1;

    // --- Direct NativeMLPredictor accessors ---
    const NativeMLPredictor& mlPredictor() const {
        return txService_.getRiskEngine().getMLPredictor();
    }

    double mlBias() const { return mlPredictor().getBias(); }
    double mlOptimalThreshold() const { return mlPredictor().getOptimalThreshold(); }
    bool mlLoadedFromFile() const { return mlPredictor().isLoadedFromFile(); }
    QString mlModelPath() const { return resolveEpfdDataPath("model_weights.json"); }

    double mlWeightAt(int idx, double fallback = 0.0) const {
        const auto& w = mlPredictor().getWeights();
        return (idx >= 0 && idx < static_cast<int>(w.size())) ? w[idx] : fallback;
    }

    bool reloadMLModel() {
        const bool ok = txService_.getRiskEngine().reloadModel(mlModelPath().toStdString());
        loadTransactionsFromFile();
        return ok;
    }

    void reloadMLAndDataset() {
        loadMLWeights();
        loadTransactionsFromFile();
    }

    QString projectRootPath() const {
        QDir dataDir = QFileInfo(resolveEpfdDataPath("model_weights.json")).dir();
        dataDir.cdUp();
        return dataDir.absolutePath();
    }


    bool isRuleEnabled(const QString& key) const {
        for (const auto& r : rules) {
            if (r.ruleKey == key) return r.enabled;
        }
        return false;
    }

    void setRuleEnabled(const QString& key, bool enabled) {
        QString targetCode;
        for (auto& r : rules) {
            if (r.ruleKey == key || r.ruleCode == key) {
                r.enabled = enabled;
                targetCode = r.ruleCode;
                break;
            }
        }
        for (IFraudRule* rule : txService_.getRiskEngine().getRules()) {
            if (!rule) continue;
            const QString id = QString::fromStdString(rule->getId());
            if (id == targetCode || QString::fromStdString(rule->getName()) == key) {
                rule->setEnabled(enabled);
            }
        }
    }

    VelocityRule* velocityRule() {
        for (IFraudRule* r : txService_.getRiskEngine().getRules()) {
            if (auto* v = dynamic_cast<VelocityRule*>(r)) return v;
        }
        return nullptr;
    }

    HighAmountRule* highAmountRule() {
        for (IFraudRule* r : txService_.getRiskEngine().getRules()) {
            if (auto* h = dynamic_cast<HighAmountRule*>(r)) return h;
        }
        return nullptr;
    }

    DeviceRiskRule* deviceRiskRule() {
        for (IFraudRule* r : txService_.getRiskEngine().getRules()) {
            if (auto* d = dynamic_cast<DeviceRiskRule*>(r)) return d;
        }
        return nullptr;
    }

    void updateRuleAndPolicySettings(int maxVelTx, int velWindowSec, double velPts,
                                     double highAmtUsd, double highAmtMult, double highAmtPts,
                                     double devPts, double blPts,
                                     double wRules, double wMl, double wProfile) {
        if (auto* v = velocityRule()) {
            v->setMaxTransactions(maxVelTx);
            v->setWindowSeconds(velWindowSec);
            v->setRiskContribution(velPts);
        }
        if (auto* h = highAmountRule()) {
            h->setMaxAmountThreshold(highAmtUsd);
            h->setMultiplierThreshold(highAmtMult);
            h->setRiskContribution(highAmtPts);
        }
        if (auto* d = deviceRiskRule()) {
            d->setRiskContribution(devPts);
        }
        if (auto* bl = txService_.getRiskEngine().getBlacklistRule()) {
            bl->setRiskContribution(blPts);
        }

        RiskPolicy pol = txService_.getRiskEngine().getPolicy();
        pol.weight_rules = wRules;
        pol.weight_ml = wMl;
        pol.weight_profile = wProfile;
        txService_.getRiskEngine().setPolicy(pol);

        for (auto& r : rules) {
            if (r.ruleKey == "VelocityRule") {
                r.weightPoints = static_cast<int>(velPts);
                r.descVi = QString("Tối đa %1 giao dịch / %2 giây (+%3 điểm)").arg(maxVelTx).arg(velWindowSec).arg(velPts, 0, 'f', 0);
                r.descEn = QString("Max %1 transactions / %2s window (+%3 pts)").arg(maxVelTx).arg(velWindowSec).arg(velPts, 0, 'f', 0);
            } else if (r.ruleKey == "HighAmountRule") {
                r.weightPoints = static_cast<int>(highAmtPts);
                r.descVi = QString("Ngưỡng > $%1 hoặc %2x TB (+%3 điểm)").arg(highAmtUsd, 0, 'f', 0).arg(highAmtMult, 0, 'f', 1).arg(highAmtPts, 0, 'f', 0);
                r.descEn = QString("Threshold > $%1 or %2x avg (+%3 pts)").arg(highAmtUsd, 0, 'f', 0).arg(highAmtMult, 0, 'f', 1).arg(highAmtPts, 0, 'f', 0);
            } else if (r.ruleKey == "BlacklistRule") {
                r.weightPoints = static_cast<int>(blPts);
                r.descVi = QString("Khớp IP / Tài khoản / Số thẻ bị cấm (+%1 điểm)").arg(blPts, 0, 'f', 0);
                r.descEn = QString("Matches banned IP / Account / Card (+%1 pts)").arg(blPts, 0, 'f', 0);
            } else if (r.ruleKey == "DeviceRiskRule") {
                r.weightPoints = static_cast<int>(devPts);
                r.descVi = QString("Phát hiện máy ảo / thiết bị rủi ro (+%1 điểm)").arg(devPts, 0, 'f', 0);
                r.descEn = QString("Detects virtual / compromised device (+%1 pts)").arg(devPts, 0, 'f', 0);
            }
        }
    }

    int countAccountsForCustomer(const QString& custId) const {
        int c = 0;
        for (const auto& a : accounts) {
            if (a.customerId == custId) ++c;
        }
        return c;
    }

    void sortReviewQueueDescending() {
        std::sort(reviewQueue.begin(), reviewQueue.end(),
                  [](const ReviewQueueItem& a, const ReviewQueueItem& b) {
                      return a.riskScore > b.riskScore;
                  });
    }

    // Thực thi giao dịch qua TransactionService thật và đồng bộ UI + CSV
    TransactionRowRecord executeEngineTransaction(const CustomTxInput& input,
                                                  TransactionType txType = TransactionType::BUY,
                                                  bool recordBurstForVelocity = false,
                                                  int burstCount = 1) {
        const QDateTime now = QDateTime::currentDateTime();
        const QString txId = QString("TXN-%1-%2").arg(now.toString("yyyyMMdd")).arg(txCounter++);

        QString custName = input.customerId;
        double profileScore = 10.0;
        for (const auto& c : customers) {
            if (c.customerId == input.customerId) {
                custName = c.fullName;
                break;
            }
        }
        if (Customer* cPtr = txService_.getCustomerDAL().getById(input.customerId.toStdString())) {
            profileScore = cPtr->getBaselineRiskScore();
        }

        Location loc(input.country.toStdString(), input.city.toStdString(), input.lat, input.lon);
        Device dev(input.deviceId.toStdString(), input.deviceIp.toStdString(), input.isVirtual, input.isHacker);
        Merchant mer(txType == TransactionType::BUY ? "M_POS_ONLINE" : "M_BANK_COUNTER",
                     !input.merchantName.isEmpty() ? input.merchantName.toStdString()
                     : (txType == TransactionType::TOPUP ? "Counter Deposit"
                     : (txType == TransactionType::WITHDRAW ? "Counter Withdraw" : "Online Merchant")),
                     txType == TransactionType::BUY ? "5411" : "6011", 5.0);
        Timestamp tp = Timestamp(std::chrono::seconds(now.toSecsSinceEpoch()));

        // Nếu là kịch bản Velocity Burst: đẩy trước (burstCount - 1) giao dịch hợp lệ nhỏ qua Engine để Deque 60s tích lũy thật và đồng bộ đầy đủ
        if (recordBurstForVelocity && burstCount > 1) {
            for (int i = 1; i < burstCount; ++i) {
                CustomTxInput burstIn = input;
                burstIn.amount = 12.0;
                burstIn.isVirtual = false;
                burstIn.isHacker = false;
                burstIn.deviceId = "DEV_BURST";
                burstIn.deviceIp = "14.232.208.10";
                executeEngineTransaction(burstIn, TransactionType::BUY, false, 1);
            }
        }

        Transaction coreTx(txId.toStdString(), txType,
                           input.customerId.toStdString(), input.accountId.toStdString(),
                           input.amount, "USD", loc, dev, input.cardNumber.toStdString(), mer, tp);

        TransactionResult res;
        if (input.bypassDalCheck) {
            Customer* cPtr = txService_.getCustomerDAL().getById(input.customerId.toStdString());
            Customer tempCust(input.customerId.toStdString(), custName.toStdString(),
                              "custom@epfd.vn", "0900000000", loc);
            const Customer& custRef = cPtr ? *cPtr : tempCust;
            res.assessment = txService_.getRiskEngine().assessRisk(coreTx, custRef);
            res.action = txService_.getDecisionEngine().decide(coreTx, custRef, res.assessment);
            res.assessment.setDecision(res.action);
            res.success = (res.action == DecisionAction::APPROVE);
            if (res.action == DecisionAction::CHALLENGE ||
                res.action == DecisionAction::REVIEW ||
                res.action == DecisionAction::BLOCK) {
                txService_.pushToReviewQueue(res.assessment);
            }
        } else {
            res = txService_.processTransaction(coreTx);
        }

        double distanceKm = 5.0;
        if (Customer* cPtr = txService_.getCustomerDAL().getById(input.customerId.toStdString())) {
            if (loc.isValid() && cPtr->getHomeLocation().isValid()) {
                distanceKm = loc.distanceTo(cPtr->getHomeLocation());
            }
        }

        TransactionRowRecord tx;
        tx.txId = txId;
        tx.timestamp = now.toString("HH:mm:ss");
        tx.customerId = input.customerId;
        tx.customerName = custName;
        tx.accountId = input.accountId;
        tx.location = input.country.isEmpty() ? input.city : QString("%1, %2").arg(input.city, input.country);
        tx.deviceIp = input.deviceIp;
        tx.cardNumber = input.cardNumber;
        tx.amount = input.amount;
        tx.velocity60s = recordBurstForVelocity ? burstCount : 1;
        tx.deviceRisk = (input.isVirtual || input.isHacker);
        tx.ruleScore = res.assessment.getRuleScore();
        tx.mlProbability = res.assessment.getMlScore() / 100.0;
        tx.profileScore = profileScore;
        tx.riskScore = res.assessment.getCombinedScore();

        QStringList reasons;
        for (const auto& r : res.assessment.getReasons()) {
            reasons << QString::fromStdString(r);
        }
        if (reasons.isEmpty() && !res.message.empty()) {
            reasons << QString::fromStdString(res.message);
        }
        tx.primaryReason = reasons.join(" + ");

        int statusCode = static_cast<int>(coreTx.getStatus());
        int isFraudFlag = 0;
        if (res.action == DecisionAction::BLOCK) {
            tx.decision = "BLOCK";
            statusCode = static_cast<int>(TransactionStatus::BLOCKED);
            isFraudFlag = 1;
            countBlocked++;
        } else if (res.action == DecisionAction::REVIEW) {
            tx.decision = "REVIEW";
            statusCode = static_cast<int>(TransactionStatus::WAIT_REVIEW);
            countReview++;
        } else if (res.action == DecisionAction::CHALLENGE) {
            tx.decision = "CHALLENGE";
            statusCode = static_cast<int>(TransactionStatus::VERIFY_OTP);
            tx.otpChallengePending = true;
            tx.otpBypassDal = input.bypassDalCheck;
            countReview++;
        } else {
            tx.decision = "APPROVE";
            statusCode = static_cast<int>(TransactionStatus::APPROVED);
            countApproved++;
        }
        countTotalSample++;

        // Đồng bộ số dư tài khoản từ DAL
        if (Account* updatedAcc = txService_.getAccountDAL().getById(input.accountId.toStdString())) {
            for (auto& a : accounts) {
                if (a.accountId == input.accountId) {
                    a.balance = updatedAcc->getBalance();
                    break;
                }
            }
        }

        // Cập nhật dailyCounts và waveBuckets cho TrendChart thật
        const QDate today = now.date();
        auto& dayPair = dailyCounts[today];
        if (tx.decision == "APPROVE") dayPair.first += 1;
        else dayPair.second += 1;

        if (waveBuckets.isEmpty()) {
            waveBuckets.push_back({now.toString("HH:mm"), 0, 0});
        }
        auto& lastBucket = waveBuckets.last();
        if (lastBucket.validCount + lastBucket.suspiciousCount >= 220) {
            waveBuckets.push_back({now.toString("HH:mm:ss"), 0, 0});
            if (waveBuckets.size() > 24) waveBuckets.pop_front();
        }
        if (tx.decision == "APPROVE") waveBuckets.last().validCount += 1;
        else waveBuckets.last().suspiciousCount += 1;

        recentTransactions.prepend(tx);
        if (recentTransactions.size() > 100) recentTransactions.pop_back();

        appendTransactionToCsv(tx, static_cast<int>(txType), input.accountId, now.toSecsSinceEpoch(),
                               input.city, input.country, input.lat, input.lon,
                               input.deviceId, input.deviceIp, input.cardNumber,
                               QString::fromStdString(mer.getMerchantId()),
                               QString::fromStdString(mer.getName()),
                               txType == TransactionType::BUY ? QString("5411") : QString("6011"),
                               statusCode, distanceKm, isFraudFlag);

        if (tx.decision == "BLOCK" || tx.decision == "REVIEW" || tx.decision == "CHALLENGE") {
            addAlertAndReviewItem(tx, res.assessment.getMlScore());
        }
        return tx;
    }

    // Giải quyết OTP Challenge qua TransactionService::resolveChallengeTransaction
    bool resolveChallengeOtp(TransactionRowRecord& tx, bool otpVerified) {
        Location loc("VN", "Da Nang", 16.0544, 108.2022);
        Device dev("DEV_OTP", tx.deviceIp.toStdString(), tx.deviceRisk, tx.deviceRisk);
        Merchant mer("M_OTP", "OTP Verification", "5411", 5.0);
        Transaction coreTx(tx.txId.toStdString(), TransactionType::BUY,
                           tx.customerId.toStdString(), tx.accountId.toStdString(),
                           tx.amount, "USD", loc, dev, tx.cardNumber.toStdString(), mer);
        RiskAssessment asmObj("ASM_" + tx.txId.toStdString(), tx.txId.toStdString(),
                              tx.ruleScore, tx.mlProbability * 100.0, tx.riskScore,
                              RiskLevel::MEDIUM, DecisionAction::CHALLENGE, {}, {},
                              std::chrono::system_clock::now());

        bool ok = false;
        if (tx.otpBypassDal) {
            txService_.removeFromReviewQueue(tx.txId.toStdString());
            ok = otpVerified;
            if (!ok) {
                txService_.pushToReviewQueue(asmObj);
            }
        } else {
            ok = txService_.resolveChallengeTransaction(coreTx, otpVerified, asmObj);
        }
        if (ok) {
            tx.decision = "APPROVE";
            tx.otpChallengePending = false;
            tx.primaryReason += " [OTP Verified]";
            if (countReview > 0) countReview--;
            countApproved++;
            updateTransactionStatusAndSave(tx.txId, "APPROVE", static_cast<int>(TransactionStatus::APPROVED), 0);
            for (int i = 0; i < reviewQueue.size(); ++i) {
                if (reviewQueue[i].txId == tx.txId) {
                    reviewQueue.removeAt(i);
                    break;
                }
            }
            if (Account* updatedAcc = txService_.getAccountDAL().getById(tx.accountId.toStdString())) {
                for (auto& a : accounts) {
                    if (a.accountId == tx.accountId) {
                        a.balance = updatedAcc->getBalance();
                        break;
                    }
                }
            }
        } else {
            tx.decision = "REVIEW";
            tx.otpChallengePending = false;
            tx.primaryReason += " [OTP Failed -> REVIEW]";
            updateTransactionStatusAndSave(tx.txId, "REVIEW", static_cast<int>(TransactionStatus::WAIT_REVIEW), 0);
        }
        return ok;
    }

    // Chạy 1 trong 3 kịch bản demo qua TransactionService::processTransaction()
    TransactionRowRecord runDemoScenario(int scenarioId) {
        auto findAccountFor = [&](const QString& cid, const QString& fallbackAcc) -> QString {
            for (const auto& a : accounts) {
                if (a.customerId == cid) return a.accountId;
            }
            return fallbackAcc;
        };

        CustomTxInput in;
        if (scenarioId == 1) {
            in.customerId = customers.isEmpty() ? "CUST_ALICE" : customers[0].customerId;
            in.accountId = findAccountFor(in.customerId, "ACC_001");
            in.city = "Da Nang";
            in.country = "VN";
            in.lat = 16.0544;
            in.lon = 108.2022;
            in.amount = 45.00;
            in.deviceId = "DEV_ALICE_PHONE";
            in.deviceIp = "14.232.208.10";
            in.cardNumber = "411111******1111";
            return executeEngineTransaction(in, TransactionType::BUY, false, 1);
        } else if (scenarioId == 2) {
            in.customerId = (customers.size() > 1) ? customers[1].customerId : "CUST_BOB";
            in.accountId = findAccountFor(in.customerId, "ACC_002");
            in.city = "Ho Chi Minh";
            in.country = "VN";
            in.lat = 10.8231;
            in.lon = 106.6300;
            in.amount = 1480.00;
            in.deviceId = "DEV_EMULATOR_01";
            in.deviceIp = "185.220.101.5";
            in.cardNumber = "400012******9010";
            in.isVirtual = true;
            in.isHacker = true;
            return executeEngineTransaction(in, TransactionType::BUY, true, 6);
        } else {
            in.customerId = (customers.size() > 2) ? customers[2].customerId : "CUST_CHARLIE";
            in.accountId = findAccountFor(in.customerId, "ACC_003");
            in.city = "Paris";
            in.country = "FR";
            in.lat = 48.8566;
            in.lon = 2.3522;
            in.amount = 8200.00;
            in.deviceId = "DEV_REMOTE";
            in.deviceIp = "198.51.100.44";
            in.cardNumber = "5105105105105100";
            return executeEngineTransaction(in, TransactionType::BUY, false, 1);
        }
    }

    TransactionRowRecord recordAccountTransaction(const QString& customerId,
                                                  const QString& accountId,
                                                  bool isDeposit,
                                                  double amount) {
        CustomTxInput in;
        in.customerId = customerId;
        in.accountId = accountId;
        in.amount = amount;
        in.city = "Da Nang";
        in.country = "VN";
        in.lat = 16.0544;
        in.lon = 108.2022;
        for (const auto& c : customers) {
            if (c.customerId == customerId && !c.city.isEmpty()) {
                in.city = c.city;
                break;
            }
        }
        in.deviceId = "DEV_COUNTER";
        in.deviceIp = "127.0.0.1";
        in.cardNumber = "COUNTER_TX";
        return executeEngineTransaction(in, isDeposit ? TransactionType::TOPUP : TransactionType::WITHDRAW, false, 1);
    }

    void addAlertAndReviewItem(const TransactionRowRecord& tx, double mlScore) {
        FraudAlertRecord alert;
        alert.alertId = QString("ALT-%1").arg(alertCounter++, 4, 10, QChar('0'));
        alert.ruleName = tx.primaryReason.split(' ').first();
        alert.timeStr = tx.timestamp;
        alert.score = tx.riskScore;
        alert.title = QString("%1 (%2)").arg(tx.decision == "BLOCK" ? "Blocked Tx" : "Review Required", tx.customerName);
        alert.details = QString("%1 • $%2 • %3").arg(tx.txId).arg(tx.amount, 0, 'f', 2).arg(tx.location);
        alert.severity = (tx.decision == "BLOCK") ? "critical" : "high";
        priorityAlerts.prepend(alert);
        if (priorityAlerts.size() > 6) priorityAlerts.pop_back();

        ReviewQueueItem rq;
        rq.txId = tx.txId;
        rq.customerId = tx.customerId;
        rq.deviceIp = tx.deviceIp;
        rq.cardNumber = tx.cardNumber;
        rq.amount = tx.amount;
        rq.riskScore = tx.riskScore;
        rq.ruleScore = tx.ruleScore;
        rq.mlScore = mlScore;
        rq.profileScore = tx.profileScore;
        rq.primaryReason = tx.primaryReason;
        rq.recommendedAction = tx.decision;
        rq.detailLog = QString(
            "Transaction ID : %1\n"
            "Customer       : %2 (%3)\n"
            "Location       : %4\n"
            "Amount         : $%5 USD\n"
            "Velocity (60s) : %6 tx/min | Device Risk: %7\n"
            "--------------------------------------------------\n"
            "Rule Score (50%)    : %8 / 100\n"
            "ML Score   (40%)    : %9 / 100 (P=%10)\n"
            "Profile    (10%)    : %11 / 100\n"
            "FINAL RISK SCORE    : %12 -> %13\n"
            "Primary Trigger     : %14"
        ).arg(tx.txId, tx.customerId, tx.customerName, tx.location)
         .arg(tx.amount, 0, 'f', 2)
         .arg(tx.velocity60s)
         .arg(tx.deviceRisk ? "HIGH (Emulator/Proxy)" : "LOW (Trusted)")
         .arg(tx.ruleScore, 0, 'f', 1)
         .arg(mlScore, 0, 'f', 1)
         .arg(tx.mlProbability, 0, 'f', 4)
         .arg(tx.profileScore, 0, 'f', 1)
         .arg(tx.riskScore, 0, 'f', 1)
         .arg(tx.decision, tx.primaryReason);

        reviewQueue.push_back(rq);
        sortReviewQueueDescending();
    }

    static CustomerRiskTier parseRiskTier(const QString& t) {
        if (t == "ESTABLISHED") return CustomerRiskTier::ESTABLISHED;
        if (t == "TRUSTED") return CustomerRiskTier::TRUSTED;
        if (t == "SUSPICIOUS") return CustomerRiskTier::SUSPICIOUS;
        if (t == "BANNED") return CustomerRiskTier::BANNED;
        return CustomerRiskTier::NEW;
    }

    static AccountStatus parseAccountStatus(const QString& s) {
        if (s == "FROZEN") return AccountStatus::FROZEN;
        if (s == "CLOSED") return AccountStatus::CLOSED;
        return AccountStatus::ACTIVE;
    }

    QString nextCustomerId() {
        int n = customers.size() + 1;
        while (true) {
            QString cand = QString("CUST-%1").arg(n, 3, 10, QChar('0'));
            bool exists = false;
            for (const auto& c : customers) {
                if (c.customerId == cand) { exists = true; break; }
            }
            if (!exists) return cand;
            ++n;
        }
    }

    QString nextAccountId() {
        int n = 6000 + accounts.size();
        while (true) {
            QString cand = QString("ACC-%1").arg(n);
            bool exists = false;
            for (const auto& a : accounts) {
                if (a.accountId == cand) { exists = true; break; }
            }
            if (!exists) return cand;
            ++n;
        }
    }

    void addAndSaveCustomer(const CustomerRecord& rec) {
        customers.push_back(rec);
        Location loc("Vietnam", rec.city.toStdString(), 16.0544, 108.2022);
        Customer c(rec.customerId.toStdString(), rec.fullName.toStdString(),
                   rec.email.toStdString(), rec.phone.toStdString(), loc,
                   parseRiskTier(rec.riskTier), rec.kycVerified);
        txService_.getCustomerDAL().insert(c);
        txService_.getCustomerDAL().saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
    }

    void updateAndSaveCustomer(const CustomerRecord& rec) {
        Customer* ptr = txService_.getCustomerDAL().getById(rec.customerId.toStdString());
        if (ptr) {
            ptr->setRiskTier(parseRiskTier(rec.riskTier));
            ptr->setKycVerified(rec.kycVerified);
            txService_.getCustomerDAL().saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
        }
    }

    void addAndSaveAccount(const AccountRecord& rec) {
        accounts.push_back(rec);
        Account a(rec.accountId.toStdString(), rec.customerId.toStdString(),
                  rec.balance, rec.currency.toStdString(), parseAccountStatus(rec.status));
        txService_.getAccountDAL().insert(a);
        txService_.getAccountDAL().saveToFile(resolveEpfdDataPath("accounts.txt").toStdString());
        Customer* cust = txService_.getCustomerDAL().getById(rec.customerId.toStdString());
        if (cust) {
            cust->addLinkedAccount(rec.accountId.toStdString());
            txService_.getCustomerDAL().saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
        }
    }

    void updateAndSaveAccount(const AccountRecord& rec) {
        Account* ptr = txService_.getAccountDAL().getById(rec.accountId.toStdString());
        if (ptr) {
            ptr->setBalance(rec.balance);
            if (rec.status == "FROZEN") ptr->freeze();
            else if (rec.status == "CLOSED") ptr->close();
            else ptr->unfreeze();
            txService_.getAccountDAL().saveToFile(resolveEpfdDataPath("accounts.txt").toStdString());
        }
    }

    void addAndSaveBlacklist(const QString& type, const QString& val) {
        if (type == "IP") blacklistIps.prepend({"IP", val, "ACTIVE"});
        else if (type == "ACC") blacklistAccounts.prepend({"ACC", val, "ACTIVE"});
        else blacklistCards.prepend({"CARD", val, "ACTIVE"});

        if (BlacklistRule* bl = txService_.getRiskEngine().getBlacklistRule()) {
            if (type == "IP") bl->addBlacklistedIP(val.toStdString());
            else bl->addBlacklistedAccount(val.toStdString());
            bl->saveBlacklistToFile(resolveEpfdDataPath("blacklist.txt").toStdString());
        }
    }

    void removeAndSaveBlacklist(const QString& type, const QString& val) {
        auto removeFrom = [&](QVector<BlacklistItemRecord>& vec) {
            for (int i = 0; i < vec.size(); ++i) {
                if (vec[i].value == val) {
                    vec.removeAt(i);
                    break;
                }
            }
        };
        if (type == "IP") removeFrom(blacklistIps);
        else if (type == "ACC") removeFrom(blacklistAccounts);
        else removeFrom(blacklistCards);

        if (BlacklistRule* bl = txService_.getRiskEngine().getBlacklistRule()) {
            if (type == "IP") bl->removeBlacklistedIP(val.toStdString());
            else bl->removeBlacklistedAccount(val.toStdString());
            bl->saveBlacklistToFile(resolveEpfdDataPath("blacklist.txt").toStdString());
        }
    }

    void approveReviewItem(int row) {
        if (row < 0 || row >= reviewQueue.size()) return;
        const QString txId = reviewQueue[row].txId;
        const QString prevAction = reviewQueue[row].recommendedAction;
        txService_.removeFromReviewQueue(txId.toStdString());
        updateTransactionStatusAndSave(txId, "APPROVE", static_cast<int>(TransactionStatus::APPROVED), 0);
        if (prevAction == "BLOCK") {
            if (countBlocked > 0) countBlocked--;
        } else {
            if (countReview > 0) countReview--;
        }
        countApproved++;
        reviewQueue.removeAt(row);
    }

    void confirmFraudReviewItem(int row) {
        if (row < 0 || row >= reviewQueue.size()) return;
        const ReviewQueueItem item = reviewQueue[row];
        txService_.removeFromReviewQueue(item.txId.toStdString());
        updateTransactionStatusAndSave(item.txId, "BLOCK", static_cast<int>(TransactionStatus::BLOCKED), 1);
        if (item.recommendedAction != "BLOCK") {
            if (countReview > 0) countReview--;
            countBlocked++;
        }

        for (auto& a : accounts) {
            if (a.customerId == item.customerId) {
                a.status = "FROZEN";
                updateAndSaveAccount(a);
            }
        }
        for (auto& c : customers) {
            if (c.customerId == item.customerId) {
                c.riskTier = "BANNED";
                updateAndSaveCustomer(c);
                break;
            }
        }
        if (!item.deviceIp.isEmpty() && item.deviceIp != "127.0.0.1") {
            addAndSaveBlacklist("IP", item.deviceIp);
        }
        reviewQueue.removeAt(row);
    }

    void updateTransactionStatusAndSave(const QString& txId, const QString& newDecision, int newStatusCode, int newIsFraud) {
        for (auto& t : recentTransactions) {
            if (t.txId == txId) {
                t.decision = newDecision;
                break;
            }
        }
        const QString csvPath = resolveEpfdDataPath("transactions.csv");
        QFile inFile(csvPath);
        if (!inFile.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        QStringList lines;
        QTextStream in(&inFile);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (line.startsWith(txId + ",")) {
                QStringList cols = line.split(',');
                if (cols.size() >= 22) {
                    cols[17] = QString::number(newStatusCode);
                    cols[21] = QString::number(newIsFraud);
                    line = cols.join(',');
                }
            }
            lines.push_back(line);
        }
        inFile.close();

        QFile outFile(csvPath);
        if (outFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            QTextStream out(&outFile);
            for (const QString& l : lines) {
                out << l << "\n";
            }
        }
    }

private:
    void loadMLWeights() {
        QFile f(mlWeights.modelPath);
        if (!f.open(QIODevice::ReadOnly)) return;
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (!doc.isObject()) return;
        const QJsonObject root = doc.object();
        if (root.contains("bias")) mlWeights.bias = root["bias"].toDouble(mlWeights.bias);
        if (root.contains("optimal_threshold")) {
            mlWeights.optimalThreshold = root["optimal_threshold"].toDouble(mlWeights.optimalThreshold);
        }
        if (root.contains("weights") && root["weights"].isArray()) {
            const QJsonArray w = root["weights"].toArray();
            if (w.size() >= 1) mlWeights.wAmount     = w[0].toDouble(mlWeights.wAmount);
            if (w.size() >= 2) mlWeights.wVelocity   = w[1].toDouble(mlWeights.wVelocity);
            if (w.size() >= 3) mlWeights.wDistance   = w[2].toDouble(mlWeights.wDistance);
            if (w.size() >= 4) mlWeights.wDeviceRisk = w[3].toDouble(mlWeights.wDeviceRisk);
        } else if (root.contains("features") && root["features"].isObject()) {
            const QJsonObject feat = root["features"].toObject();
            mlWeights.wAmount     = feat["amount"].toDouble(mlWeights.wAmount);
            mlWeights.wVelocity   = feat["velocity_count"].toDouble(mlWeights.wVelocity);
            mlWeights.wDistance   = feat["geo_distance_km"].toDouble(mlWeights.wDistance);
            mlWeights.wDeviceRisk = feat["is_device_risk"].toDouble(mlWeights.wDeviceRisk);
        }
        mlWeights.loadedFromFile = true;
        txService_.getRiskEngine().getMLPredictor().loadModel(mlWeights.modelPath.toStdString());
    }


    void initRules() {
        rules = {
            {"VelocityRule",   "RULE_001_VELOCITY",        "VelocityRule",
             "Tối đa 5 giao dịch / 60 giây (+30 điểm)",
             "Max 5 transactions / 60s window (+30 pts)", 30, true},
            {"HighAmountRule", "RULE_002_HIGH_AMOUNT",     "HighAmountRule",
             "Ngưỡng giá trị lớn >= $3,000 hoặc 3x TB (+25 điểm)",
             "High value >= $3,000 or 3x avg (+25 pts)", 25, true},
            {"BlacklistRule",  "RULE_003_BLACKLIST_MATCH", "BlacklistRule",
             "Khớp IP / Tài khoản / Số thẻ bị cấm (+50 điểm)",
             "Matches banned IP / Account / Card (+50 pts)", 50, true},
            {"DeviceRiskRule", "RULE_004_DEVICE_RISK",     "DeviceRiskRule",
             "Phát hiện máy ảo / thiết bị rủi ro (+30 điểm)",
             "Detects virtual / compromised device (+30 pts)", 30, true}
        };
    }

    void appendTransactionToCsv(const TransactionRowRecord& tx,
                                  int typeCode,
                                  const QString& accountId,
                                  qint64 epochSec,
                                  const QString& city,
                                  const QString& country,
                                  double lat,
                                  double lon,
                                  const QString& deviceId,
                                  const QString& deviceIp,
                                  const QString& cardNumber,
                                  const QString& merchantId,
                                  const QString& merchantName,
                                  const QString& merchantMcc,
                                  int statusCode,
                                  double distanceKm,
                                  int isFraudFlag) {
        const QString csvPath = resolveEpfdDataPath("transactions.csv");
        const bool existed = QFile::exists(csvPath);
        QFile file(csvPath);
        if (!file.open(QIODevice::Append | QIODevice::Text)) return;
        QTextStream out(&file);
        if (!existed) {
            out << "tx_id,type,customer_id,account_id,amount,currency,timestamp,city,country,latitude,longitude,device_id,device_ip,card_number,merchant_id,merchant_name,merchant_mcc,status,velocity_count,geo_distance_km,is_device_risk,is_fraud\n";
        }
        out << tx.txId << "," << typeCode << ","
            << tx.customerId << ","
            << accountId << ","
            << QString::number(tx.amount, 'f', 2) << ",USD,"
            << epochSec << ","
            << city << "," << country << ","
            << QString::number(lat, 'f', 4) << ","
            << QString::number(lon, 'f', 4) << ","
            << deviceId << "," << deviceIp << "," << cardNumber << ","
            << merchantId << "," << merchantName << "," << merchantMcc << ","
            << statusCode << ","
            << tx.velocity60s << ","
            << QString::number(distanceKm, 'f', 1) << ","
            << (tx.deviceRisk ? 1 : 0) << ","
            << isFraudFlag << "\n";
    }

    void initCustomersAndAccounts() {
        customers.clear();
        accounts.clear();

        if (txService_.getCustomerDAL().loadFromFile(resolveEpfdDataPath("customers.txt").toStdString())) {
            for (const auto& c : txService_.getCustomerDAL().getAll()) {
                customers.push_back({
                    QString::fromStdString(c.getCustomerId()),
                    QString::fromStdString(c.getFullName()),
                    QString::fromStdString(c.getEmail()),
                    QString::fromStdString(c.getPhoneNumber()),
                    QString::fromStdString(c.getHomeLocation().getCity()),
                    QString::fromStdString(std::string(toString(c.getRiskTier()))),
                    c.isKycVerified()
                });
            }
        }

        if (txService_.getAccountDAL().loadFromFile(resolveEpfdDataPath("accounts.txt").toStdString())) {
            for (const auto& a : txService_.getAccountDAL().getAll()) {
                accounts.push_back({
                    QString::fromStdString(a.getAccountId()),
                    QString::fromStdString(a.getCustomerId()),
                    a.getBalance(),
                    QString::fromStdString(a.getCurrency()),
                    QString::fromStdString(std::string(toString(a.getStatus())))
                });
            }
        }
    }

    void initBlacklist() {
        blacklistIps.clear();
        blacklistCards.clear();
        blacklistAccounts.clear();
        const QString blPath = resolveEpfdDataPath("blacklist.txt");
        if (BlacklistRule* bl = txService_.getRiskEngine().getBlacklistRule()) {
            bl->loadBlacklistFromFile(blPath.toStdString());
        }
        QFile file(blPath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith("#")) continue;
            QString t;
            QString v;
            QString st = "ACTIVE";
            if (line.contains(':')) {
                const int idx = line.indexOf(':');
                t = line.left(idx).trimmed().toUpper();
                v = line.mid(idx + 1).trimmed();
            } else {
                const QStringList p = line.split('|');
                if (p.size() >= 2) {
                    t = p[0].trimmed().toUpper();
                    v = p[1].trimmed();
                    if (p.size() >= 3) st = p[2].trimmed();
                }
            }
            if (t == "IP" && !v.isEmpty()) blacklistIps.push_back({t, v, st});
            else if (t == "ACC" && !v.isEmpty()) blacklistAccounts.push_back({t, v, st});
            else if (!v.isEmpty()) blacklistCards.push_back({t, v, st});
        }
    }

    void loadTransactionsFromFile() {
        recentTransactions.clear();
        priorityAlerts.clear();
        reviewQueue.clear();
        txService_.getReviewQueue().clear();
        dailyCounts.clear();
        waveBuckets.clear();
        datasetStats = DatasetStatsRecord{};
        countTotalSample = 0;
        countApproved = 0;
        countReview = 0;
        countBlocked = 0;
        csvTotalRows = 0;
        csvFraudRows = 0;
        txCounter = 1;
        alertCounter = 1;

        QHash<QString, QString> customerNames;
        for (const auto& c : customers) {
            customerNames.insert(c.customerId, c.fullName);
        }

        QFile file(resolveEpfdDataPath("transactions.csv"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;

        QVector<TransactionRowRecord> tailRecent;
        QVector<FraudAlertRecord> tailAlerts;

        const auto& ml = txService_.getRiskEngine().getMLPredictor();
        const auto& policy = txService_.getRiskEngine().getPolicy();
        const BlacklistRule* blRule = txService_.getRiskEngine().getBlacklistRule();
        const VelocityRule* velRule = velocityRule();
        const HighAmountRule* amtRule = highAmountRule();
        const DeviceRiskRule* devRule = deviceRiskRule();

        const int velMax = velRule ? velRule->getMaxTransactions() : 5;
        const double velPts = velRule ? velRule->getRiskContribution() : 30.0;
        const double amtMax = amtRule ? amtRule->getMaxAmountThreshold() : 3000.0;
        const double amtPts = amtRule ? amtRule->getRiskContribution() : 25.0;
        const double devPts = devRule ? devRule->getRiskContribution() : 30.0;
        const double blPts = blRule ? blRule->getRiskContribution() : 50.0;

        struct CsvRowMini { QString label; bool isValid; };
        QVector<CsvRowMini> allWaveRows;

        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith('#') || line.startsWith("tx_id")) continue;
            const QStringList cols = line.split(',');
            if (cols.size() < 18) continue;

            const QString txId = cols[0].trimmed();
            const QString custId = cols[2].trimmed();
            const QString accId = cols[3].trimmed();
            const double amount = cols[4].toDouble();
            const qint64 epochSec = cols[6].toLongLong();
            const QString city = cols[7].trimmed();
            const QString country = cols[8].trimmed();
            const QString deviceId = cols[11].trimmed();
            const QString deviceIp = cols[12].trimmed();
            const QString cardNum = cols[13].trimmed();
            const QString merchantName = cols[15].trimmed();
            const int statusCode = cols[17].toInt();
            const int velocity = (cols.size() > 18) ? cols[18].toInt() : 1;
            const double distanceKm = (cols.size() > 19) ? cols[19].toDouble() : 10.0;
            const bool devRisk = (cols.size() > 20) ? (cols[20].toInt() != 0) : false;
            const int isFraud = (cols.size() > 21) ? cols[21].toInt() : 0;
            csvTotalRows++;
            if (isFraud == 1) csvFraudRows++;

            double ruleScore = 0.0;
            QStringList reasons;
            if ((!velRule || velRule->isEnabled()) && velocity > velMax) {
                ruleScore += velPts;
                reasons << QString("VelocityRule (%1 tx/60s)").arg(velocity);
            }
            if ((!amtRule || amtRule->isEnabled()) && amount >= amtMax) {
                ruleScore += amtPts;
                reasons << QString("HighAmountRule ($%1)").arg(amount, 0, 'f', 0);
            }
            if ((!devRule || devRule->isEnabled()) && devRisk) {
                ruleScore += devPts;
                reasons << "DeviceRiskRule";
            }
            bool blMatch = blRule && blRule->isEnabled() &&
                           (blRule->isIPBlacklisted(deviceIp.toStdString()) ||
                            blRule->isAccountBlacklisted(accId.toStdString()) ||
                            blRule->isAccountBlacklisted(cardNum.toStdString()));
            if (blMatch) {
                ruleScore += blPts;
                reasons << "BlacklistRule";
            }
            ruleScore = std::min(100.0, ruleScore);

            const std::vector<double> feats = {
                amount, static_cast<double>(velocity), distanceKm, devRisk ? 1.0 : 0.0
            };
            const double mlProb = ml.predictProbability(feats);
            const double mlScore = mlProb * 100.0;
            const double profileScore = (isFraud || statusCode == static_cast<int>(TransactionStatus::BLOCKED)) ? 75.0
                                      : (statusCode == static_cast<int>(TransactionStatus::WAIT_REVIEW) ? 45.0 : 10.0);
            double riskScore = std::clamp(policy.weight_rules * ruleScore
                                          + policy.weight_ml * mlScore
                                          + policy.weight_profile * profileScore, 0.0, 100.0);

            QString decision = "APPROVE";
            if (statusCode == static_cast<int>(TransactionStatus::BLOCKED) ||
                statusCode == static_cast<int>(TransactionStatus::REFUNDED_FRAUD) ||
                isFraud == 1) {
                decision = "BLOCK";
                riskScore = std::max(riskScore, 80.0);
                countBlocked++;
            } else if (statusCode == static_cast<int>(TransactionStatus::WAIT_REVIEW)) {
                decision = "REVIEW";
                riskScore = std::max(riskScore, 60.0);
                countReview++;
            } else if (statusCode == static_cast<int>(TransactionStatus::VERIFY_OTP)) {
                decision = "CHALLENGE";
                riskScore = std::max(riskScore, 40.0);
                countReview++;
            } else {
                decision = "APPROVE";
                countApproved++;
            }
            countTotalSample++;

            datasetStats.totalRows++;
            if (isFraud == 1 || decision == "BLOCK") datasetStats.fraudRows++;
            else datasetStats.normalRows++;

            const QDateTime dt = QDateTime::fromSecsSinceEpoch(epochSec);
            auto& dayPair = dailyCounts[dt.date()];
            if (decision == "APPROVE") dayPair.first += 1;
            else dayPair.second += 1;
            allWaveRows.push_back({dt.toString("MM-dd HH:mm"), decision == "APPROVE"});

            TransactionRowRecord row;
            row.txId = txId;
            row.timestamp = dt.toString("HH:mm:ss");
            row.customerId = custId;
            row.customerName = customerNames.value(custId, custId);
            row.accountId = accId;
            row.location = country.isEmpty() ? city : QString("%1, %2").arg(city, country);
            row.deviceIp = deviceIp;
            row.cardNumber = cardNum;
            row.amount = amount;
            row.velocity60s = velocity;
            row.deviceRisk = devRisk;
            row.mlProbability = mlProb;
            row.ruleScore = ruleScore;
            row.profileScore = profileScore;
            row.riskScore = riskScore;
            row.decision = decision;
            row.primaryReason = reasons.isEmpty()
                ? QString("%1 • %2").arg(merchantName, deviceId)
                : reasons.join(" + ");

            tailRecent.push_back(row);
            if (tailRecent.size() > 50) tailRecent.pop_front();

            if (decision == "BLOCK" || decision == "REVIEW") {
                FraudAlertRecord alert;
                alert.alertId = QString("ALT-%1").arg(alertCounter++, 4, 10, QChar('0'));
                alert.ruleName = reasons.isEmpty() ? "RiskEngine" : reasons.first().split(' ').first();
                alert.timeStr = row.timestamp;
                alert.score = riskScore;
                alert.title = QString("%1 (%2)").arg(decision == "BLOCK" ? "Blocked Tx" : "Review Required", row.customerName);
                alert.details = QString("%1 • $%2 • %3").arg(txId).arg(amount, 0, 'f', 2).arg(row.location);
                alert.severity = (decision == "BLOCK") ? "critical" : "high";
                tailAlerts.push_back(alert);
                if (tailAlerts.size() > 6) tailAlerts.pop_front();

                ReviewQueueItem rq;
                rq.txId = txId;
                rq.customerId = custId;
                rq.deviceIp = deviceIp;
                rq.cardNumber = cardNum;
                rq.amount = amount;
                rq.riskScore = riskScore;
                rq.ruleScore = ruleScore;
                rq.mlScore = mlScore;
                rq.profileScore = profileScore;
                rq.primaryReason = row.primaryReason;
                rq.recommendedAction = decision;
                rq.detailLog = QString(
                    "Transaction ID : %1\n"
                    "Customer       : %2 (%3)\n"
                    "Location       : %4\n"
                    "Amount         : $%5 USD\n"
                    "Velocity (60s) : %6 tx/min | Device Risk: %7\n"
                    "--------------------------------------------------\n"
                    "Rule Score (50%)    : %8 / 100\n"
                    "ML Score   (40%)    : %9 / 100 (P=%10)\n"
                    "Profile    (10%)    : %11 / 100\n"
                    "FINAL RISK SCORE    : %12 -> %13\n"
                    "Primary Trigger     : %14"
                ).arg(txId, custId, row.customerName, row.location)
                 .arg(amount, 0, 'f', 2)
                 .arg(velocity)
                 .arg(devRisk ? "HIGH" : "LOW")
                 .arg(ruleScore, 0, 'f', 1)
                 .arg(mlScore, 0, 'f', 1)
                 .arg(mlProb, 0, 'f', 4)
                 .arg(profileScore, 0, 'f', 1)
                 .arg(riskScore, 0, 'f', 1)
                 .arg(decision, row.primaryReason);
                reviewQueue.push_back(rq);
            }
        }

        if (datasetStats.totalRows > 0) {
            datasetStats.fraudRatePct = 100.0 * datasetStats.fraudRows / datasetStats.totalRows;
        }

        // Chia dữ liệu thật thành 24 khung dao động đều nhau (Live Wave buckets)
        if (!allWaveRows.isEmpty()) {
            const int numBuckets = std::min(24, static_cast<int>(allWaveRows.size()));
            const double step = static_cast<double>(allWaveRows.size()) / numBuckets;
            for (int b = 0; b < numBuckets; ++b) {
                const int start = static_cast<int>(std::floor(b * step));
                const int end = std::min(static_cast<int>(allWaveRows.size()),
                                         static_cast<int>(std::floor((b + 1) * step)));
                if (start >= end) continue;
                WaveBucket wb;
                wb.label = QString("#%1").arg(b + 1);
                for (int k = start; k < end; ++k) {
                    if (allWaveRows[k].isValid) wb.validCount++;
                    else wb.suspiciousCount++;
                }
                waveBuckets.push_back(wb);
            }
        }

        txCounter = countTotalSample + 1;
        for (int i = tailRecent.size() - 1; i >= 0; --i) {
            recentTransactions.push_back(tailRecent[i]);
        }
        for (int i = tailAlerts.size() - 1; i >= 0; --i) {
            priorityAlerts.push_back(tailAlerts[i]);
        }
        sortReviewQueueDescending();
        if (reviewQueue.size() > 50) {
            reviewQueue.resize(50);
        }
        for (const auto& rq : reviewQueue) {
            RiskAssessment asmItem(
                "ASM_" + rq.txId.toStdString(),
                rq.txId.toStdString(),
                rq.ruleScore,
                rq.mlScore,
                rq.riskScore,
                rq.riskScore >= 80.0 ? RiskLevel::CRITICAL : RiskLevel::HIGH,
                rq.recommendedAction == "BLOCK" ? DecisionAction::BLOCK : DecisionAction::REVIEW,
                {}, {rq.primaryReason.toStdString()},
                std::chrono::system_clock::now()
            );
            txService_.pushToReviewQueue(asmItem);
        }
    }
};

#endif // EPFD_UI_BACKENDBRIDGE_H
