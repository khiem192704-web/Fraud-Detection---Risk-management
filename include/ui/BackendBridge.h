#ifndef EPFD_UI_BACKENDBRIDGE_H
#define EPFD_UI_BACKENDBRIDGE_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDate>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QPair>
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
#include "core/common/Types.h"

inline QString resolveEpfdDataPath(const QString& filename) {
    const QStringList candidateDirs = {
        QDir::current().filePath("data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../data"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../data")
    };
    for (const QString& dirPath : candidateDirs) {
        QDir dir(dirPath);
        if (dir.exists()) {
            return dir.filePath(filename);
        }
    }
    return QDir::current().filePath("data/" + filename);
}

/**
 * BackendBridge.h
 * - Đọc và ghi dữ liệu trực tiếp từ các file trong thư mục data/
 *   (admin.txt, customers.txt, accounts.txt, blacklist.txt, transactions.csv, model_weights.json)
 *   thông qua các lớp DAL của epfd_core.
 */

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
    QString accountId;
    QString customerName;
    QString location;
    double amount = 0.0;
    int velocity60s = 1;
    bool deviceRisk = false;
    double mlProbability = 0.0;
    double ruleScore = 0.0;
    double profileScore = 0.0;
    double riskScore = 0.0;
    QString decision; // APPROVE, CHALLENGE, REVIEW, BLOCK
    QString primaryReason;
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
    QString type;   // IP or CARD
    QString value;
    QString status; // ACTIVE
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

    double predictProbability(double amount, int velocity, double distanceKm, bool isDeviceRisk) const {
        const double z = bias
            + wAmount * amount
            + wVelocity * static_cast<double>(velocity)
            + wDistance * distanceKm
            + wDeviceRisk * (isDeviceRisk ? 1.0 : 0.0);
        return 1.0 / (1.0 + std::exp(-z));
    }
};

struct WaveBucket {
    QString label;
    int validCount = 0;
    int suspiciousCount = 0;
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
    GuiBackendState() {
        mlWeights.modelPath = resolveEpfdDataPath("model_weights.json");
        loadMLWeights();
        initRules();
        initCustomersAndAccounts();
        initBlacklist();
        loadTransactionsFromFile();
    }

    TransactionService txService_;
    MLWeightsRecord mlWeights;
    QVector<RuleToggleRecord> rules;
    QVector<CustomerRecord> customers;
    QVector<AccountRecord> accounts;
    QVector<TransactionRowRecord> allTransactions;
    QVector<TransactionRowRecord> recentTransactions;
    QVector<FraudAlertRecord> priorityAlerts;
    QVector<ReviewQueueItem> reviewQueue;
    QVector<BlacklistItemRecord> blacklistIps;
    QVector<BlacklistItemRecord> blacklistCards;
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
        for (auto& r : rules) {
            if (r.ruleKey == key) {
                r.enabled = enabled;
                break;
            }
        }
        for (IFraudRule* rule : txService_.getRiskEngine().getRules()) {
            if (rule && QString::fromStdString(rule->getName()) == key) {
                rule->setEnabled(enabled);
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

    // Chạy 1 trong 3 kịch bản demo qua TransactionService::processTransaction() và ghi vào data/transactions.csv
    TransactionRowRecord runDemoScenario(int scenarioId) {
        TransactionRowRecord tx;
        const QDateTime now = QDateTime::currentDateTime();
        tx.txId = QString("TXN-%1-%2").arg(now.toString("yyyyMMdd")).arg(txCounter++);
        tx.timestamp = now.toString("HH:mm:ss");

        auto findCustomerName = [&](const QString& cid, const QString& fallbackName) -> QString {
            for (const auto& c : customers) {
                if (c.customerId == cid) return c.fullName;
            }
            return fallbackName;
        };
        auto findAccountFor = [&](const QString& cid, const QString& fallbackAcc) -> QString {
            for (const auto& a : accounts) {
                if (a.customerId == cid) return a.accountId;
            }
            return fallbackAcc;
        };

        double distanceKm = 5.0;
        double lat = 16.0544;
        double lon = 108.2022;
        double profileScore = 10.0;
        QString city = "Da Nang";
        QString country = "VN";
        QString accountId = "ACC_001";
        QString deviceId = "DEV_ALICE_PHONE";
        QString deviceIp = "14.232.208.10";
        QString cardNumber = "411111******1111";
        QString merchantId = "M_WINMART";
        QString merchantName = "WinMart Da Nang";
        QString merchantMcc = "5411";

        if (scenarioId == 1) {
            tx.customerId = customers.isEmpty() ? "CUST_ALICE" : customers[0].customerId;
            tx.customerName = findCustomerName(tx.customerId, "Alice Nguyen");
            accountId = findAccountFor(tx.customerId, "ACC_001");
            tx.location = "Da Nang, VN";
            tx.amount = 45.00;
            tx.velocity60s = 1;
            tx.deviceRisk = false;
            distanceKm = 4.2;
            profileScore = 5.0;
        } else if (scenarioId == 2) {
            tx.customerId = (customers.size() > 1) ? customers[1].customerId : "CUST_BOB";
            tx.customerName = findCustomerName(tx.customerId, "Bob Tran");
            accountId = findAccountFor(tx.customerId, "ACC_002");
            city = "Ho Chi Minh";
            lat = 10.8231;
            lon = 106.6300;
            tx.location = "Ho Chi Minh, VN";
            tx.amount = 1480.00;
            tx.velocity60s = 7;
            tx.deviceRisk = true;
            distanceKm = 820.0;
            profileScore = 75.0;
            deviceId = "DEV_EMULATOR_01";
            deviceIp = "185.220.101.5";
            cardNumber = "400012******9010";
            merchantId = "M_SHOPEE";
            merchantName = "Shopee Mall";
            merchantMcc = "5311";
        } else {
            tx.customerId = (customers.size() > 2) ? customers[2].customerId : "CUST_CHARLIE";
            tx.customerName = findCustomerName(tx.customerId, "Charlie Le");
            accountId = findAccountFor(tx.customerId, "ACC_003");
            city = "Paris";
            country = "FR";
            lat = 48.8566;
            lon = 2.3522;
            tx.location = "Casino Paris, FR";
            tx.amount = 8200.00;
            tx.velocity60s = 2;
            tx.deviceRisk = false;
            distanceKm = 9650.0;
            profileScore = 45.0;
            deviceId = "DEV_REMOTE";
            deviceIp = "198.51.100.44";
            cardNumber = "510510******5100";
            merchantId = "M_CASINO";
            merchantName = "Casino Paris";
            merchantMcc = "7995";
        }

        // Gọi TransactionService thật từ tầng BLL (RiskEngine + DecisionEngine + DAL)
        Location loc(country.toStdString(), city.toStdString(), lat, lon);
        Device dev(deviceId.toStdString(), deviceIp.toStdString(), tx.deviceRisk, tx.deviceRisk);
        Merchant mer(merchantId.toStdString(), merchantName.toStdString(), merchantMcc.toStdString(), 5.0);
        Timestamp tp = Timestamp(std::chrono::seconds(now.toSecsSinceEpoch()));

        Transaction coreTx(tx.txId.toStdString(), TransactionType::BUY,
                           tx.customerId.toStdString(), accountId.toStdString(),
                           tx.amount, "USD", loc, dev, cardNumber.toStdString(), mer, tp);

        TransactionResult res = txService_.processTransaction(coreTx);

        tx.ruleScore = res.assessment.getRuleScore();
        const double coreMl = res.assessment.getMlScore();
        tx.mlProbability = (coreMl > 0.0)
            ? (coreMl / 100.0)
            : mlWeights.predictProbability(tx.amount, tx.velocity60s, distanceKm, tx.deviceRisk);
        const double mlScore = tx.mlProbability * 100.0;
        tx.profileScore = profileScore;
        tx.riskScore = std::max(res.assessment.getCombinedScore(),
                                std::clamp(0.5 * tx.ruleScore + 0.4 * mlScore + 0.1 * profileScore, 0.0, 100.0));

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
        DecisionAction finalAct = res.action;
        if (finalAct == DecisionAction::BLOCK || tx.riskScore > 79.99) {
            tx.decision = "BLOCK";
            statusCode = static_cast<int>(TransactionStatus::BLOCKED);
            isFraudFlag = 1;
            countBlocked++;
        } else if (finalAct == DecisionAction::REVIEW || tx.riskScore > 59.99) {
            tx.decision = "REVIEW";
            statusCode = static_cast<int>(TransactionStatus::WAIT_REVIEW);
            countReview++;
        } else if (finalAct == DecisionAction::CHALLENGE || tx.riskScore > 39.99) {
            tx.decision = "CHALLENGE";
            statusCode = static_cast<int>(TransactionStatus::VERIFY_OTP);
            countReview++;
        } else {
            tx.decision = "APPROVE";
            statusCode = static_cast<int>(TransactionStatus::APPROVED);
            countApproved++;
        }
        countTotalSample++;

        // Đồng bộ số dư tài khoản sau khi TransactionService trừ tiền (nếu APPROVE)
        if (res.success) {
            txService_.getAccountDAL().saveToFile(resolveEpfdDataPath("accounts.txt").toStdString());
            if (Account* updatedAcc = txService_.getAccountDAL().getById(accountId.toStdString())) {
                for (auto& a : accounts) {
                    if (a.accountId == accountId) {
                        a.balance = updatedAcc->getBalance();
                        break;
                    }
                }
            }
        }

        // Cập nhật dailyCounts và waveBuckets cho TrendChart thật
        recordTrendPoint(now, tx.decision == "APPROVE");

        tx.accountId = accountId;
        allTransactions.push_back(tx);
        recentTransactions.prepend(tx);
        if (recentTransactions.size() > 100) recentTransactions.pop_back();

        // Ghi trực tiếp giao dịch mới vào data/transactions.csv
        appendTransactionToCsv(tx, 0, accountId, now.toSecsSinceEpoch(), city, country,
                               deviceId, deviceIp, cardNumber, merchantId, merchantName,
                               merchantMcc, statusCode, distanceKm, isFraudFlag);

        // Nếu REVIEW hoặc BLOCK, thêm vào Cảnh báo ưu tiên và Hàng đợi rà soát
        if (tx.decision == "BLOCK" || tx.decision == "REVIEW") {
            addAlertAndReviewItem(tx, mlScore);
        }
        return tx;
    }

    TransactionRowRecord recordAccountTransaction(const QString& customerId,
                                                  const QString& accountId,
                                                  bool isDeposit,
                                                  double amount) {
        TransactionRowRecord tx;
        const QDateTime now = QDateTime::currentDateTime();
        tx.txId = QString("TXN-%1-%2").arg(now.toString("yyyyMMdd")).arg(txCounter++);
        tx.timestamp = now.toString("HH:mm:ss");
        tx.customerId = customerId;
        tx.customerName = customerId;
        QString city = "Da Nang";
        QString riskTierStr = "NEW";
        for (const auto& c : customers) {
            if (c.customerId == customerId) {
                tx.customerName = c.fullName;
                if (!c.city.isEmpty()) city = c.city;
                riskTierStr = c.riskTier;
                break;
            }
        }
        tx.location = QString("%1, VN").arg(city);
        tx.amount = amount;
        tx.velocity60s = 1;
        tx.deviceRisk = false;

        Location loc("Vietnam", city.toStdString(), 16.0544, 108.2022);
        Device dev("DEV_COUNTER", "127.0.0.1", false, false);
        Merchant mer("M_BANK_COUNTER", isDeposit ? "Counter Deposit" : "Counter Withdraw", "6011", 1.0);
        Timestamp tp = Timestamp(std::chrono::seconds(now.toSecsSinceEpoch()));
        const TransactionType txType = isDeposit ? TransactionType::TOPUP : TransactionType::WITHDRAW;

        Transaction coreTx(tx.txId.toStdString(), txType,
                           customerId.toStdString(), accountId.toStdString(),
                           amount, "USD", loc, dev, "COUNTER_TX", mer, tp);

        Customer* custPtr = txService_.getCustomerDAL().getById(customerId.toStdString());
        Customer fallbackCust(customerId.toStdString(), tx.customerName.toStdString(), "", "", loc);
        const Customer& custRef = custPtr ? *custPtr : fallbackCust;

        RiskAssessment assessment = txService_.getRiskEngine().assessRisk(coreTx, custRef);
        tx.ruleScore = assessment.getRuleScore();
        const double coreMl = assessment.getMlScore();
        tx.mlProbability = (coreMl > 0.0)
            ? (coreMl / 100.0)
            : mlWeights.predictProbability(amount, 1, 5.0, false);
        const double mlScore = tx.mlProbability * 100.0;
        tx.profileScore = (riskTierStr == "SUSPICIOUS" || riskTierStr == "BANNED") ? 70.0 : 10.0;
        tx.riskScore = std::max(assessment.getCombinedScore(),
                                std::clamp(0.5 * tx.ruleScore + 0.4 * mlScore + 0.1 * tx.profileScore, 0.0, 100.0));

        QStringList reasons;
        reasons << (isDeposit ? "Account Deposit (TOPUP)" : "Account Withdraw (WITHDRAW)");
        for (const auto& r : assessment.getReasons()) {
            reasons << QString::fromStdString(r);
        }
        tx.primaryReason = reasons.join(" + ");

        int statusCode = static_cast<int>(TransactionStatus::APPROVED);
        int isFraudFlag = 0;
        if (!isDeposit && tx.riskScore > 79.99) {
            tx.decision = "BLOCK";
            statusCode = static_cast<int>(TransactionStatus::BLOCKED);
            isFraudFlag = 1;
            countBlocked++;
        } else if (!isDeposit && tx.riskScore > 59.99) {
            tx.decision = "REVIEW";
            statusCode = static_cast<int>(TransactionStatus::WAIT_REVIEW);
            countReview++;
        } else {
            tx.decision = "APPROVE";
            statusCode = static_cast<int>(TransactionStatus::APPROVED);
            countApproved++;
        }
        countTotalSample++;

        recordTrendPoint(now, tx.decision == "APPROVE");

        tx.accountId = accountId;
        allTransactions.push_back(tx);
        recentTransactions.prepend(tx);
        if (recentTransactions.size() > 100) recentTransactions.pop_back();

        appendTransactionToCsv(tx, static_cast<int>(txType), accountId, now.toSecsSinceEpoch(),
                               city, "VN", "DEV_COUNTER", "127.0.0.1", "COUNTER_TX",
                               "M_BANK_COUNTER", isDeposit ? "Counter Deposit" : "Counter Withdraw",
                               "6011", statusCode, 5.0, isFraudFlag);

        if (tx.decision == "BLOCK" || tx.decision == "REVIEW") {
            addAlertAndReviewItem(tx, mlScore);
        }
        return tx;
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
        else blacklistCards.prepend({"CARD", val, "ACTIVE"});
        QFile file(resolveEpfdDataPath("blacklist.txt"));
        if (file.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&file);
            out << type << ":" << val << "\n";
        }
        if (BlacklistRule* bl = txService_.getRiskEngine().getBlacklistRule()) {
            bl->loadBlacklistFromFile(resolveEpfdDataPath("blacklist.txt").toStdString());
        }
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
             "Ngưỡng giá trị lớn > $3,000 (+25 điểm)",
             "High value threshold > $3,000 (+25 pts)", 25, true},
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
            << city << "," << country << ",16.0544,108.202,"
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
            else if (!v.isEmpty()) blacklistCards.push_back({t, v, st});
        }
    }

    void recordTrendPoint(const QDateTime& dt, bool isValid) {
        auto& dayPair = dailyCounts[dt.date()];
        if (isValid) dayPair.first += 1;
        else dayPair.second += 1;

        if (waveBuckets.isEmpty()) {
            waveBuckets.push_back({dt.toString("HH:mm"), 0, 0});
        }
        auto& lastBucket = waveBuckets.last();
        if (lastBucket.validCount + lastBucket.suspiciousCount >= 220) {
            waveBuckets.push_back({dt.toString("HH:mm:ss"), 0, 0});
            if (waveBuckets.size() > 24) waveBuckets.pop_front();
        }
        if (isValid) waveBuckets.last().validCount += 1;
        else waveBuckets.last().suspiciousCount += 1;
    }

    void loadTransactionsFromFile() {
        allTransactions.clear();
        recentTransactions.clear();
        priorityAlerts.clear();
        reviewQueue.clear();
        dailyCounts.clear();
        waveBuckets.clear();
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
            if (velocity >= 5) { ruleScore += 30.0; reasons << QString("VelocityRule (%1 tx/60s)").arg(velocity); }
            if (amount > 3000.0) { ruleScore += 25.0; reasons << QString("HighAmountRule ($%1)").arg(amount, 0, 'f', 0); }
            if (devRisk) { ruleScore += 30.0; reasons << "DeviceRiskRule"; }
            bool blMatch = false;
            for (const auto& ip : blacklistIps) {
                if (ip.value == deviceIp) { blMatch = true; break; }
            }
            if (!blMatch) {
                for (const auto& c : blacklistCards) {
                    if (c.value == cardNum) { blMatch = true; break; }
                }
            }
            if (blMatch) { ruleScore += 50.0; reasons << "BlacklistRule"; }
            ruleScore = std::min(100.0, ruleScore);

            const double mlProb = mlWeights.predictProbability(amount, velocity, distanceKm, devRisk);
            const double mlScore = mlProb * 100.0;
            const double profileScore = (isFraud || statusCode == static_cast<int>(TransactionStatus::BLOCKED)) ? 75.0
                                      : (statusCode == static_cast<int>(TransactionStatus::WAIT_REVIEW) ? 45.0 : 10.0);
            double riskScore = std::clamp(0.5 * ruleScore + 0.4 * mlScore + 0.1 * profileScore, 0.0, 100.0);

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

            const QDateTime dt = QDateTime::fromSecsSinceEpoch(epochSec);
            auto& dayPair = dailyCounts[dt.date()];
            if (decision == "APPROVE") dayPair.first += 1;
            else dayPair.second += 1;
            allWaveRows.push_back({dt.toString("MM-dd HH:mm"), decision == "APPROVE"});

            TransactionRowRecord row;
            row.txId = txId;
            row.timestamp = QDateTime::fromSecsSinceEpoch(epochSec).toString("HH:mm:ss");
            row.customerId = custId;
            row.accountId = accId;
            row.customerName = customerNames.value(custId, custId);
            row.location = country.isEmpty() ? city : QString("%1, %2").arg(city, country);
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

            allTransactions.push_back(row);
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
    }
};

#endif // EPFD_UI_BACKENDBRIDGE_H
