#pragma once

#include <string>
#include <vector>
#include "core/models/Transaction.h"
#include "core/models/Customer.h"
#include "core/models/Account.h"
#include "core/models/RiskAssessment.h"
#include "dsa/priorityqueue.h"
#include "engine/RiskEngine.h"
#include "engine/DecisionEngine.h"
#include "dal/AccountDAL.h"
#include "dal/CustomerDAL.h"

struct TransactionResult {
    bool success{false};
    DecisionAction action{DecisionAction::BLOCK};
    std::string message{""};
    RiskAssessment assessment;
};

// TransactionService: Lớp thực thi nghiệp vụ thanh toán (Business Logic Layer)
class TransactionService {
private:
    std::string data_dir{"data"};
    RiskEngine risk_engine;
    DecisionEngine decision_engine;
    AccountDAL account_dal;
    CustomerDAL customer_dal;
    std::vector<Transaction> transaction_history;
    PriorityQueue<RiskAssessment> review_queue;

    std::string dataFile(const std::string& filename) const;
    void initDefaultRules();

public:
    TransactionService();
    explicit TransactionService(const std::string& data_directory);
    TransactionService(const TransactionService&) = delete;
    TransactionService& operator=(const TransactionService&) = delete;

    void setDataDirectory(const std::string& data_directory);
    const std::string& getDataDirectory() const { return data_dir; }

    // Xử lý một giao dịch với thông tin tài khoản và khách hàng truyền trực tiếp
    TransactionResult processTransaction(Transaction& tx, Account& acc, const Customer& cust);

    // Xử lý một giao dịch hoàn chỉnh qua tra cứu tầng DAL
    TransactionResult processTransaction(Transaction& tx);

    // Đăng ký một luật gian lận mới vào hệ thống
    void addRule(IFraudRule* rule);

    RiskEngine& getRiskEngine() { return risk_engine; }
    const RiskEngine& getRiskEngine() const { return risk_engine; }

    // Hàng đợi rà soát rủi ro ưu tiên (PriorityQueue)
    const PriorityQueue<RiskAssessment>& getReviewQueue() const { return review_queue; }
    PriorityQueue<RiskAssessment>& getReviewQueue() { return review_queue; }
    int getReviewQueueSize() const { return review_queue.size(); }
    void pushToReviewQueue(const RiskAssessment& assessment) { review_queue.push(assessment); }
    bool removeFromReviewQueue(const std::string& tx_id);
    bool resolveChallengeTransaction(Transaction& tx, bool otp_verified, RiskAssessment& assessment);

    DecisionEngine& getDecisionEngine() { return decision_engine; }
    const DecisionEngine& getDecisionEngine() const { return decision_engine; }

    // Truy cập các đối tượng tầng DAL
    AccountDAL& getAccountDAL() { return account_dal; }
    CustomerDAL& getCustomerDAL() { return customer_dal; }

    const std::vector<Transaction>& getHistory() const { return transaction_history; }
};
