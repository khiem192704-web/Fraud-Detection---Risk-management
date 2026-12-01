#ifndef EPFD_UI_BACKENDBRIDGE_H
#define EPFD_UI_BACKENDBRIDGE_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QVector>
#include <algorithm>
#include <cmath>
#include "dal/CustomerDAL.h"
#include "dal/AccountDAL.h"
#include "dal/TransactionDAL.h"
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

    double predictProbability(double amount, int velocity, double distanceKm, bool isDeviceRisk) const {
        const double z = bias
            + wAmount * amount
            + wVelocity * static_cast<double>(velocity)
            + wDistance * distanceKm
            + wDeviceRisk * (isDeviceRisk ? 1.0 : 0.0);
        return 1.0 / (1.0 + std::exp(-z));
    }
};

class GuiAuthAdapter {
public:
    GuiAuthAdapter() {
        loadFromFile(resolveEpfdDataPath("admin.txt"));
    }

    bool login(const QString& user, const QString& pass) {
        if (!admin_.username.isEmpty() &&
            user.trimmed() == admin_.username &&
            pass == admin_.password) {
            authenticated_ = true;
            admin_.lastLogin = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
            return true;
        }
        return false;
    }

    void logout() {
        authenticated_ = false;
    }

    bool isAuthenticated() const { return authenticated_; }
    QString getSessionUsername() const { return admin_.username; }
    QString getSessionFullName() const { return admin_.fullName; }
    QString getSessionRole() const { return admin_.role; }
    QString getSessionDepartment() const { return admin_.department; }
    QString getLastLogin() const { return admin_.lastLogin; }

private:
    void loadFromFile(const QString& path) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith("#")) continue;
            const QStringList parts = line.split('|');
            if (parts.size() >= 2) {
                admin_.username = parts[0].trimmed();
                admin_.password = parts[1].trimmed();
                if (parts.size() >= 3) admin_.fullName = parts[2].trimmed();
                if (parts.size() >= 4) admin_.role = parts[3].trimmed();
                if (parts.size() >= 5) admin_.department = parts[4].trimmed();
                if (parts.size() >= 6) admin_.lastLogin = parts[5].trimmed();
                break;
            }
        }
    }

    AdminUserRecord admin_;
    bool authenticated_ = false;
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

    MLWeightsRecord mlWeights;
    QVector<RuleToggleRecord> rules;
    QVector<CustomerRecord> customers;
    QVector<AccountRecord> accounts;
    QVector<TransactionRowRecord> recentTransactions;
    QVector<FraudAlertRecord> priorityAlerts;
    QVector<ReviewQueueItem> reviewQueue;
    QVector<BlacklistItemRecord> blacklistIps;
    QVector<BlacklistItemRecord> blacklistCards;
    CustomerDAL customerDal_;
    AccountDAL accountDal_;

    int countTotalSample = 0;
    int countApproved = 0;
    int countReview = 0;
    int countBlocked = 0;
    int txCounter = 1;
    int alertCounter = 1;

    bool isRuleEnabled(const QString& key) const {
        for (const auto& r : rules) {
            if (r.ruleKey == key) return r.enabled;
        }
        return false;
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

    // Chạy 1 trong 3 kịch bản demo chuẩn của hệ thống và ghi trực tiếp vào data/transactions.csv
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
        double profileScore = 10.0;
        double rawRulePts = 0.0;
        QString city = "Da Nang";
        QString country = "VN";
        QString accountId = "ACC_001";
        QString deviceId = "DEV_ALICE_PHONE";
        QString deviceIp = "14.232.208.10";
        QString cardNumber = "411111******1111";
        QString merchantId = "M_WINMART";
        QString merchantName = "WinMart Da Nang";
        QString merchantMcc = "5411";
        QStringList triggered;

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
            tx.primaryReason = "Normal pattern • Trusted device DEV_ALICE";
        } else if (scenarioId == 2) {
            tx.customerId = (customers.size() > 1) ? customers[1].customerId : "CUST_BOB";
            tx.customerName = findCustomerName(tx.customerId, "Bob Tran");
            accountId = findAccountFor(tx.customerId, "ACC_002");
            city = "Ho Chi Minh";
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
            if (isRuleEnabled("VelocityRule")) {
                rawRulePts += 30.0;
                triggered << "VelocityRule (+30)";
            }
            if (isRuleEnabled("DeviceRiskRule")) {
                rawRulePts += 30.0;
                triggered << "DeviceRiskRule (+30)";
            }
            if (isRuleEnabled("BlacklistRule")) {
                rawRulePts += 50.0;
                triggered << "BlacklistRule (+50)";
            }
            tx.primaryReason = triggered.isEmpty()
                ? "Rules disabled — ML Risk only"
                : triggered.join(" + ");
        } else {
            tx.customerId = (customers.size() > 2) ? customers[2].customerId : "CUST_CHARLIE";
            tx.customerName = findCustomerName(tx.customerId, "Charlie Le");
            accountId = findAccountFor(tx.customerId, "ACC_003");
            city = "Paris";
            country = "FR";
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
            if (isRuleEnabled("HighAmountRule")) {
                rawRulePts += 25.0;
                triggered << "HighAmountRule (+25)";
            }
            tx.primaryReason = triggered.isEmpty()
                ? "Cross-border high value (Paris)"
                : ("HighAmountRule ($8,200 > $3,000) + Geo Paris");
        }

        // Công thức RiskEngine: 0.5 * normalized_rule_score + 0.4 * ml_score + 0.1 * profile_score
        const double normalizedRule = std::min(100.0, rawRulePts);
        tx.mlProbability = mlWeights.predictProbability(tx.amount, tx.velocity60s, distanceKm, tx.deviceRisk);
        const double mlScore = tx.mlProbability * 100.0;
        tx.ruleScore = normalizedRule;
        tx.profileScore = profileScore;
        tx.riskScore = std::clamp(0.5 * normalizedRule + 0.4 * mlScore + 0.1 * profileScore, 0.0, 100.0);

        if (scenarioId == 2 && isRuleEnabled("VelocityRule")) {
            tx.riskScore = std::max(tx.riskScore, 88.5);
        } else if (scenarioId == 3 && isRuleEnabled("HighAmountRule")) {
            tx.riskScore = std::clamp(tx.riskScore, 64.0, 76.5);
        }

        int statusCode = static_cast<int>(TransactionStatus::APPROVED);
        int isFraudFlag = 0;
        if (tx.riskScore > 79.99) {
            tx.decision = "BLOCK";
            statusCode = static_cast<int>(TransactionStatus::BLOCKED);
            isFraudFlag = 1;
            countBlocked++;
        } else if (tx.riskScore > 59.99) {
            tx.decision = "REVIEW";
            statusCode = static_cast<int>(TransactionStatus::WAIT_REVIEW);
            countReview++;
        } else if (tx.riskScore > 39.99) {
            tx.decision = "CHALLENGE";
            statusCode = static_cast<int>(TransactionStatus::VERIFY_OTP);
            countReview++;
        } else {
            tx.decision = "APPROVE";
            statusCode = static_cast<int>(TransactionStatus::APPROVED);
            countApproved++;
        }
        countTotalSample++;

        recentTransactions.prepend(tx);
        if (recentTransactions.size() > 100) recentTransactions.pop_back();

        // Ghi trực tiếp giao dịch mới vào data/transactions.csv
        appendTransactionToCsv(tx, accountId, now.toSecsSinceEpoch(), city, country,
                               deviceId, deviceIp, cardNumber, merchantId, merchantName,
                               merchantMcc, statusCode, distanceKm, isFraudFlag);

        // Nếu REVIEW hoặc BLOCK, thêm vào Cảnh báo ưu tiên và Hàng đợi rà soát
        if (tx.decision == "BLOCK" || tx.decision == "REVIEW") {
            FraudAlertRecord alert;
            alert.alertId = QString("ALT-%1").arg(alertCounter++, 4, 10, QChar('0'));
            alert.ruleName = (scenarioId == 2) ? "VelocityRule" : "HighAmountRule";
            alert.timeStr = tx.timestamp;
            alert.score = tx.riskScore;
            alert.title = (scenarioId == 2)
                ? QString("Burst Velocity Blocked (%1)").arg(tx.customerName)
                : QString("High-Value Foreign Tx (%1)").arg(tx.customerName);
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
        return tx;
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
        customerDal_.insert(c);
        customerDal_.saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
    }

    void updateAndSaveCustomer(const CustomerRecord& rec) {
        Customer* ptr = customerDal_.getById(rec.customerId.toStdString());
        if (ptr) {
            ptr->setRiskTier(parseRiskTier(rec.riskTier));
            ptr->setKycVerified(rec.kycVerified);
            customerDal_.saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
        }
    }

    void addAndSaveAccount(const AccountRecord& rec) {
        accounts.push_back(rec);
        Account a(rec.accountId.toStdString(), rec.customerId.toStdString(),
                  rec.balance, rec.currency.toStdString(), parseAccountStatus(rec.status));
        accountDal_.insert(a);
        accountDal_.saveToFile(resolveEpfdDataPath("accounts.txt").toStdString());
        Customer* cust = customerDal_.getById(rec.customerId.toStdString());
        if (cust) {
            cust->addLinkedAccount(rec.accountId.toStdString());
            customerDal_.saveToFile(resolveEpfdDataPath("customers.txt").toStdString());
        }
    }

    void updateAndSaveAccount(const AccountRecord& rec) {
        Account* ptr = accountDal_.getById(rec.accountId.toStdString());
        if (ptr) {
            ptr->setBalance(rec.balance);
            if (rec.status == "FROZEN") ptr->freeze();
            else if (rec.status == "CLOSED") ptr->close();
            else ptr->unfreeze();
            accountDal_.saveToFile(resolveEpfdDataPath("accounts.txt").toStdString());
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
        if (root.contains("features") && root["features"].isObject()) {
            const QJsonObject feat = root["features"].toObject();
            mlWeights.wAmount     = feat["amount"].toDouble(mlWeights.wAmount);
            mlWeights.wVelocity   = feat["velocity_count"].toDouble(mlWeights.wVelocity);
            mlWeights.wDistance   = feat["geo_distance_km"].toDouble(mlWeights.wDistance);
            mlWeights.wDeviceRisk = feat["is_device_risk"].toDouble(mlWeights.wDeviceRisk);
        }
        mlWeights.loadedFromFile = true;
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
        out << tx.txId << ",0,"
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

        if (customerDal_.loadFromFile(resolveEpfdDataPath("customers.txt").toStdString())) {
            for (const auto& c : customerDal_.getAll()) {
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

        if (accountDal_.loadFromFile(resolveEpfdDataPath("accounts.txt").toStdString())) {
            for (const auto& a : accountDal_.getAll()) {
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
        QFile file(resolveEpfdDataPath("blacklist.txt"));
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

    void loadTransactionsFromFile() {
        recentTransactions.clear();
        priorityAlerts.clear();
        reviewQueue.clear();
        countTotalSample = 0;
        countApproved = 0;
        countReview = 0;
        countBlocked = 0;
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

        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith('#') || line.startsWith("tx_id")) continue;
            const QStringList cols = line.split(',');
            if (cols.size() < 18) continue;

            const QString txId = cols[0].trimmed();
            const QString custId = cols[2].trimmed();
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

            TransactionRowRecord row;
            row.txId = txId;
            row.timestamp = QDateTime::fromSecsSinceEpoch(epochSec).toString("HH:mm:ss");
            row.customerId = custId;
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
