#include "engine/rules/BlacklistRule.h"
#include <fstream>
#include <sstream>
BlacklistRule::BlacklistRule(double contribution) {
    // TODO 1: Gán giá trị contribution vào biến thành viên risk_contribution
    // Gợi ý:
    this->risk_contribution = contribution;
}
std::string BlacklistRule::getId() const {
    // TODO 2: Trả về mã định danh duy nhất của luật ("RULE_003_BLACKLIST_MATCH")
    // Gợi ý:
    return "RULE_003_BLACKLIST_MATCH";
}
std::string BlacklistRule::getName() const {
    // TODO 3: Trả về tên mô tả ngắn gọn của luật
    // Gợi ý:
    return "Blacklisted IP or Account Detection";
}
FraudRuleCategory BlacklistRule::getCategory() const {
    // TODO 4: Trả về danh mục FraudRuleCategory::BLACKLIST_MATCH
    // Gợi ý:
    return FraudRuleCategory::BLACKLIST_MATCH;
}
double BlacklistRule::getRiskContribution() const {
    // TODO 5: Trả về điểm rủi ro đóng góp khi vi phạm luật
    // Gợi ý:
    return risk_contribution;
}
void BlacklistRule::addBlacklistedIP(const std::string& ip, const std::string& reason) {
    // TODO 6: Thêm IP và lý do vào bảng băm blacklisted_ips (Thao tác O(1))
    // Gợi ý:
    blacklisted_ips[ip]=reason;
}
void BlacklistRule::addBlacklistedAccount(const std::string& account_id, const std::string& reason) {
    // TODO 7: Thêm mã tài khoản và lý do vào bảng băm blacklisted_accounts (Thao tác O(1))
    // Gợi ý:
    blacklisted_accounts[account_id]=reason;
}
bool BlacklistRule::isIPBlacklisted(const std::string& ip) const {
    // TODO 8: Tra cứu IP trong bảng băm xem có tồn tại hay không (Độ phức tạp O(1))
    // Gợi ý:
    return blacklisted_ips.find(ip)!=blacklisted_ips.end();
}
bool BlacklistRule::isAccountBlacklisted(const std::string& account_id) const {
    // TODO 9: Tra cứu mã tài khoản trong bảng băm xem có tồn tại hay không (Độ phức tạp O(1))
    // Gợi ý:
    return blacklisted_accounts.find(account_id)!=blacklisted_accounts.end();
}
bool BlacklistRule::evaluate(
    const Transaction& tx,
    const Customer& /*customer*/,
    FraudAlert& out_alert
) {
    // TODO 10: Thẩm định xem giao dịch có vi phạm danh sách đen hay không:
    // 1. Kiểm tra isIPBlacklisted(tx.GetIP_Address())
    // 2. Kiểm tra isAccountBlacklisted(tx.GetAccountID())
    // 3. Nếu vi phạm:
    //    - Gán out_alert = FraudAlert(...) với mức độ nghiêm trọng CRITICAL (RiskLevel::CRITICAL)
    //    - return true;
    // 4. Nếu không nằm trong danh sách đen: return false;
    //
    // Gợi ý:
    if (isIPBlacklisted(tx.GetIP_Address())) {
        out_alert = FraudAlert(
            "ALT_" + tx.GetTransactionID() + "_BLK_IP",
            tx.GetTransactionID(),
            getId(),
            getName(),
            "Địa chỉ IP nằm trong danh sách đen (Blacklist): " + tx.GetIP_Address(),
            getCategory(),
            getRiskContribution(),
            RiskLevel::CRITICAL
        );
        return true;
    }
    if (isAccountBlacklisted(tx.GetAccountID()) || (!tx.getRawCardNumber().empty() && isAccountBlacklisted(tx.getRawCardNumber()))) {
        out_alert = FraudAlert(
            "ALT_" + tx.GetTransactionID() + "_BLK_ACC",
            tx.GetTransactionID(),
            getId(),
            getName(),
            "Tài khoản hoặc Thẻ nằm trong danh sách đen (Blacklist)",
            getCategory(),
            getRiskContribution(),
            RiskLevel::CRITICAL
        );
        return true;
    }
    return false;
}
bool BlacklistRule::removeBlacklistedIP(const std::string& ip) {
    return blacklisted_ips.erase(ip) > 0;
}
bool BlacklistRule::removeBlacklistedAccount(const std::string& account_id) {
    return blacklisted_accounts.erase(account_id) > 0;
}
void BlacklistRule::clearAll() {
    blacklisted_ips.clear();
    blacklisted_accounts.clear();
}
void BlacklistRule::loadBlacklistFromFile(const std::string& filepath) {
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) return;
    clearAll();
    std::string line;
    auto trim = [](std::string s) {
        while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
        size_t i = 0;
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
        return s.substr(i);
    };
    while (std::getline(ifs, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (line.rfind("IP:", 0) == 0) {
            addBlacklistedIP(trim(line.substr(3)));
        } else if (line.rfind("CARD:", 0) == 0) {
            addBlacklistedAccount(trim(line.substr(5)));
        } else if (line.rfind("ACC:", 0) == 0) {
            addBlacklistedAccount(trim(line.substr(4)));
        } else {
            size_t sep = line.find('|');
            if (sep != std::string::npos) {
                std::string t = trim(line.substr(0, sep));
                std::string rest = trim(line.substr(sep + 1));
                size_t sep2 = rest.find('|');
                std::string val = trim(sep2 != std::string::npos ? rest.substr(0, sep2) : rest);
                if (t == "IP") addBlacklistedIP(val);
                else if (!val.empty()) addBlacklistedAccount(val);
            }
        }
    }
}

void BlacklistRule::saveBlacklistToFile(const std::string& filepath) const {
    std::ofstream ofs(filepath, std::ios::trunc);
    if (!ofs.is_open()) return;
    ofs << "# Danh sach den IP, Tai khoan va The toan cau\n";
    for (const auto& kv : blacklisted_ips) {
        ofs << "IP:" << kv.first << "\n";
    }
    for (const auto& kv : blacklisted_accounts) {
        std::string prefix = (kv.first.rfind("ACC", 0) == 0) ? "ACC:" : "CARD:";
        ofs << prefix << kv.first << "\n";
    }
}

void BlacklistRule::appendBlacklistToFile(const std::string& type, const std::string& value, const std::string& filepath) {
    std::ofstream ofs(filepath, std::ios::app);
    if (ofs.is_open()) {
        ofs << type << ":" << value << "\n";
    }
}
