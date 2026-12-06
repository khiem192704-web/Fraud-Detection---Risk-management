#include "bll/TransactionService.h"
#include "engine/rules/HighAmountRule.h"
#include "engine/rules/VelocityRule.h"
#include "engine/rules/DeviceRiskRule.h"
#include "engine/rules/BlacklistRule.h"

TransactionService::TransactionService() {
    // Nạp dữ liệu tài khoản và khách hàng từ tầng DAL
    account_dal.loadFromFile("data/accounts.txt");
    customer_dal.loadFromFile("data/customers.txt");

    // Đăng ký bộ 4 luật mặc định vào RiskEngine
    risk_engine.registerRule(new HighAmountRule(3000.0, 3.0, 25.0));
    risk_engine.registerRule(new VelocityRule(5, std::chrono::seconds(60), 30.0));
    risk_engine.registerRule(new DeviceRiskRule(30.0));
    
    auto* blRule = new BlacklistRule(50.0);
    blRule->loadBlacklistFromFile("data/blacklist.txt");
    risk_engine.registerRule(blRule);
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

    // 3. Kiểm tra số dư tài khoản
    if (!acc.hasSufficientBalance(tx.GetAmount())) {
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
        acc.withdraw(tx.GetAmount()); // Trừ tiền tài khoản
        tx.approve();
        res.success = true;
        res.message = "Giao dịch được CHẤP THUẬN (APPROVE). Đã trừ tiền thành công!";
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
        account_dal.saveToFile("data/accounts.txt");
    }

    return res;
}
