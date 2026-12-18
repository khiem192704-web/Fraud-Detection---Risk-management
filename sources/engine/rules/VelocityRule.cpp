#include "engine/rules/VelocityRule.h"
VelocityRule::VelocityRule(
    int max_txs,
    std::chrono::seconds duration,
    double contribution
){
    // TODO 1: Gán các tham số cấu hình cửa sổ trượt vào biến thành viên
    // Gợi ý:
    this->max_transactions = max_txs;
    this->window_duration = duration;
    this->risk_contribution = contribution;
}
std::string VelocityRule::getId() const {
    // TODO 2: Trả về mã định danh duy nhất của luật ("RULE_001_VELOCITY")
    // Gợi ý:
    return "RULE_001_VELOCITY";
}
std::string VelocityRule::getName() const {
    // TODO 3: Trả về tên mô tả ngắn gọn của luật
    // Gợi ý:
    return "High Transaction Frequency (Velocity)";
}
FraudRuleCategory VelocityRule::getCategory() const {
    // TODO 4: Trả về danh mục FraudRuleCategory::RAPID_TRANSACTIONS
    // Gợi ý:
    return FraudRuleCategory::RAPID_TRANSACTIONS;
}
double VelocityRule::getRiskContribution() const {
    // TODO 5: Trả về điểm rủi ro đóng góp khi luật bị vi phạm
    // Gợi ý:
    return risk_contribution;
}

void VelocityRule::reset() {
    customer_windows.clear();
}
bool VelocityRule::evaluate(
    const Transaction& tx,
    const Customer& customer,
    FraudAlert& out_alert
){
    const std::string key = customer.getCustomerId().empty() ? tx.GetCustomerID() : customer.getCustomerId();
    Deque<Timestamp>& sliding_window = customer_windows[key];
    Timestamp now=tx.GetTimestamp();
    while (!sliding_window.empty()) {
        auto diff = std::chrono::duration_cast<std::chrono::seconds>(now - sliding_window.front()).count();
        if (diff > window_duration.count()) {
            sliding_window.pop_front();
        } else {
            break;
        }
    }
    sliding_window.push_back(now);
    if (sliding_window.size() > max_transactions) {
        out_alert = FraudAlert(
            "ALT_" + tx.GetTransactionID() + "_VEL",
            tx.GetTransactionID(),
            getId(),
            getName(),
            "Tần suất giao dịch bất thường: "+std::to_string(sliding_window.size())+" giao dịch trong " + std::to_string(window_duration.count())+"s",
            getCategory(),
            getRiskContribution(),
            RiskLevel::HIGH
        );
        return true;
    }
    return false;
}
