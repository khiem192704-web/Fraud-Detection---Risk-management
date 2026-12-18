#include "bll/TransactionService.h"
#include "engine/rules/HighAmountRule.h"
#include "engine/rules/VelocityRule.h"
#include "engine/rules/DeviceRiskRule.h"
#include "engine/rules/BlacklistRule.h"

std::string TransactionService::dataFile(const std::string& filename) const {
    if (data_dir.empty()) return filename;
    char last = data_dir.back();
    if (last == '/' || last == '\\') return data_dir + filename;
    return data_dir + "/" + filename;
}

void TransactionService::initDefaultRules() {
    risk_engine.registerRule(new HighAmountRule(3000.0, 3.0, 25.0));
    risk_engine.registerRule(new VelocityRule(5, std::chrono::seconds(60), 30.0));
    risk_engine.registerRule(new DeviceRiskRule(30.0));

    auto* blRule = new BlacklistRule(50.0);
    blRule->loadBlacklistFromFile(dataFile("blacklist.txt"));
    risk_engine.registerRule(blRule);
}

TransactionService::TransactionService() : data_dir("data"), risk_engine("data/model_weights.json") {
    account_dal.loadFromFile(dataFile("accounts.txt"));
    customer_dal.loadFromFile(dataFile("customers.txt"));
    initDefaultRules();
}

TransactionService::TransactionService(const std::string& data_directory)
    : data_dir(data_directory), risk_engine(dataFile("model_weights.json")) {
    account_dal.loadFromFile(dataFile("accounts.txt"));
    customer_dal.loadFromFile(dataFile("customers.txt"));
    initDefaultRules();
}

void TransactionService::setDataDirectory(const std::string& data_directory) {
    data_dir = data_directory;
    account_dal.loadFromFile(dataFile("accounts.txt"));
    customer_dal.loadFromFile(dataFile("customers.txt"));
    risk_engine.reloadModel(dataFile("model_weights.json"));
    if (auto* bl = risk_engine.getBlacklistRule()) {
        bl->loadBlacklistFromFile(dataFile("blacklist.txt"));
    }
}

bool TransactionService::removeFromReviewQueue(const std::string& tx_id) {
    PriorityQueue<RiskAssessment> rebuilt;
    bool removed = false;
    while (!review_queue.empty()) {
        RiskAssessment item = review_queue.top();
        review_queue.pop();
        if (!removed && item.getTransactionId() == tx_id) {
            removed = true;
            continue;
        }
        rebuilt.push(item);
    }
    review_queue = rebuilt;
    return removed;
}

bool TransactionService::resolveChallengeTransaction(Transaction& tx, bool otp_verified, RiskAssessment& assessment) {
    removeFromReviewQueue(tx.GetTransactionID());
    Account* acc = account_dal.getById(tx.GetAccountID());
    if (otp_verified && acc && acc->isActive()) {
        if (tx.GetType() == TransactionType::TOPUP) {
            acc->deposit(tx.GetAmount());
        } else {
            if (!acc->hasSufficientBalance(tx.GetAmount())) {
                tx.reject();
                assessment.setDecision(DecisionAction::BLOCK);
                return false;
            }
            acc->withdraw(tx.GetAmount());
        }
        tx.approve();
        assessment.setDecision(DecisionAction::APPROVE);
        account_dal.saveToFile(dataFile("accounts.txt"));
        return true;
    }
    tx.sendToReview();
    assessment.setDecision(DecisionAction::REVIEW);
    review_queue.push(assessment);
    return false;
}

void TransactionService::addRule(IFraudRule* rule) {
    risk_engine.registerRule(rule);
}

TransactionResult TransactionService::processTransaction(Transaction& tx, Account& acc, const Customer& cust) {
    TransactionResult res;

    // 1. Kiểm tra tính hợp lệ số tiền
    if (tx.GetAmount() <= 0.0) {
        res.success = false;
        res.action = DecisionAction::BLOCK;
        res.message = "Lỗi: Số tiền giao dịch không hợp lệ (<= 0)!";
        tx.reject();
        return res;
    }

    // 2. Kiểm tra trạng thái tài khoản
    if (!acc.isActive()) {
        res.success = false;
        res.action = DecisionAction::BLOCK;
        res.message = "Lỗi: Tài khoản nguồn đang bị ĐÓNG BĂNG hoặc BỊ KHÓA!";
        tx.reject();
        return res;
    }

    // 3. Kiểm tra số dư tài khoản (bỏ qua nếu là nạp tiền TOPUP)
    if (tx.GetType() != TransactionType::TOPUP && !acc.hasSufficientBalance(tx.GetAmount())) {
        res.success = false;
        res.action = DecisionAction::BLOCK;
        res.message = "Lỗi: Số dư không đủ để thực hiện giao dịch!";
        tx.reject();
        return res;
    }

    // 4. Thẩm định rủi ro tự chủ (RiskEngine)
    RiskAssessment assessment = risk_engine.assessRisk(tx, cust);

    // 5. Ra quyết định nghiệp vụ (DecisionEngine)
    DecisionAction action = decision_engine.decide(tx, cust, assessment);
    assessment.setDecision(action);
    res.assessment = assessment;
    res.action = action;

    // 6. Thực thi kết quả tài chính
    if (action == DecisionAction::APPROVE) {
        if (tx.GetType() == TransactionType::TOPUP) {
            acc.deposit(tx.GetAmount());
            res.message = "Giao dịch nạp tiền được CHẤP THUẬN (APPROVE). Đã cộng tiền thành công!";
        } else {
            acc.withdraw(tx.GetAmount()); // Trừ tiền tài khoản
            res.message = "Giao dịch được CHẤP THUẬN (APPROVE). Đã trừ tiền thành công!";
        }
        tx.approve();
        res.success = true;
    } else if (action == DecisionAction::CHALLENGE) {
        tx.challenge();
        review_queue.push(assessment);
        res.success = false;
        res.message = "Giao dịch có nghi vấn (CHALLENGE). Yêu cầu xác thực thêm OTP!";
    } else if (action == DecisionAction::REVIEW) {
        tx.sendToReview();
        review_queue.push(assessment);
        res.success = false;
        res.message = "Giao dịch bị TẠM GIỮ (REVIEW). Đã chuyển sang hàng đợi thẩm định!";
    } else {
        tx.reject();
        review_queue.push(assessment);
        res.success = false;
        res.message = "Giao dịch bị TỪ CHỐI (BLOCK) do rủi ro vượt ngưỡng an toàn!";
    }

    // 7. Lưu vào lịch sử giao dịch
    transaction_history.push_back(tx);
    return res;
}

TransactionResult TransactionService::processTransaction(Transaction& tx) {
    TransactionResult res;

    // 1. Kiểm tra sự tồn tại của Tài khoản qua DAL
    Account* acc = account_dal.getById(tx.GetAccountID());
    if (!acc) {
        res.success = false;
        res.action = DecisionAction::BLOCK;
        res.message = "Lỗi: Không tìm thấy tài khoản nguồn ID: " + tx.GetAccountID();
        tx.reject();
        return res;
    }

    // 2. Tìm thông tin khách hàng tương ứng qua DAL
    Customer* cust = customer_dal.getById(tx.GetCustomerID());
    Customer current_cust;
    if (cust) {
        current_cust = *cust;
    } else {
        current_cust = Customer(tx.GetCustomerID(), "Standard Customer", "user@bank.com", "0900000000", tx.GetLocation());
    }

    // 3. Xử lý nghiệp vụ với Account và Customer
    res = processTransaction(tx, *acc, current_cust);

    // 4. Đồng bộ dữ liệu xuống đĩa nếu giao dịch thành công
    if (res.success) {
        account_dal.saveToFile(dataFile("accounts.txt"));
    }

    return res;
}
