#ifndef EPFD_UI_I18N_H
#define EPFD_UI_I18N_H

#include <QHash>
#include <QObject>
#include <QString>

enum class Language {
    VIETNAMESE,
    ENGLISH
};

class I18n : public QObject {
    Q_OBJECT
public:
    static I18n& instance() {
        static I18n inst;
        return inst;
    }

    Language language() const { return lang_; }

    void setLanguage(Language lang) {
        if (lang_ == lang) return;
        lang_ = lang;
        emit languageChanged(lang_);
    }

    void toggleLanguage() {
        setLanguage(lang_ == Language::VIETNAMESE ? Language::ENGLISH : Language::VIETNAMESE);
    }

    QString langCode() const {
        return lang_ == Language::VIETNAMESE ? "VI" : "EN";
    }

    QString trText(const QString& key) const {
        const auto& table = (lang_ == Language::VIETNAMESE) ? vi_ : en_;
        auto it = table.constFind(key);
        return (it != table.constEnd()) ? it.value() : key;
    }

signals:
    void languageChanged(Language newLang);

private:
    I18n() : lang_(Language::VIETNAMESE) {
        initStrings();
    }

    void initStrings() {
        // --- Login Dialog ---
        vi_["login_title"]        = "PBL2 SECURITY GATEWAY";
        en_["login_title"]        = "PBL2 SECURITY GATEWAY";
        vi_["login_sub"]          = "Hệ thống Phát hiện Gian lận Thanh toán & Quản trị Rủi ro (EPFD-RAS)";
        en_["login_sub"]          = "Electronic Payment Fraud Detection & Risk Administration System";
        vi_["login_role_title"]   = "Cổng xác thực Quản trị viên SOC";
        en_["login_role_title"]   = "SOC Administrator Authentication Portal";
        vi_["login_role_desc"]    = "Giám sát giao dịch theo thời gian thực, thẩm định đa tầng (60s Sliding Window, Blacklist, Native ML) và điều phối hàng đợi rà soát rủi ro.";
        en_["login_role_desc"]    = "Real-time payment monitoring, multi-layer risk evaluation (60s Sliding Window, Blacklist, Native ML), and priority review queue administration.";
        vi_["lbl_username"]       = "Tên đăng nhập";
        en_["lbl_username"]       = "Username";
        vi_["lbl_password"]       = "Mật khẩu";
        en_["lbl_password"]       = "Password";
        vi_["ph_username"]        = "Nhập tài khoản quản trị (vd: admin)";
        en_["ph_username"]        = "Enter admin username (e.g. admin)";
        vi_["ph_password"]        = "Nhập mật khẩu bảo mật";
        en_["ph_password"]        = "Enter security password";
        vi_["btn_login"]          = "Đăng nhập hệ thống";
        en_["btn_login"]          = "Sign In";
        vi_["btn_exit"]           = "Thoát";
        en_["btn_exit"]           = "Exit";
        vi_["err_login_empty"]    = "Vui lòng nhập đầy đủ tên đăng nhập và mật khẩu.";
        en_["err_login_empty"]    = "Please enter both username and password.";
        vi_["err_login_invalid"]  = "Sai thông tin xác thực trong data/admin.txt. Vui lòng thử lại.";
        en_["err_login_invalid"]  = "Invalid credentials against data/admin.txt. Please try again.";

        // --- Header & Sidebar ---
        vi_["app_subtitle"]       = "Phát hiện Gian lận & Quản trị Rủi ro";
        en_["app_subtitle"]       = "Fraud Detection & Risk Control";
        vi_["ph_search"]          = "Tìm mã giao dịch, số tiền, quyết định...";
        en_["ph_search"]          = "Filter transaction ID, amount, decision...";
        vi_["btn_about"]          = "Giới thiệu hệ thống";
        en_["btn_about"]          = "System Overview";
        vi_["engine_ready"]       = "● Engine sẵn sàng";
        en_["engine_ready"]       = "● Engine Ready";
        vi_["menu_logout"]        = "Đăng xuất";
        en_["menu_logout"]        = "Sign Out";

        vi_["nav_dashboard"]      = "Tổng quan";
        en_["nav_dashboard"]      = "Dashboard";
        vi_["nav_customers"]      = "Giao dịch & Khách hàng";
        en_["nav_customers"]      = "Transactions & Customers";
        vi_["nav_risk_engine"]    = "Động cơ rủi ro";
        en_["nav_risk_engine"]    = "Risk Engine Queue";
        vi_["nav_blacklist"]      = "Luật gian lận & Blacklist";
        en_["nav_blacklist"]      = "Rules & Blacklist";
        vi_["nav_ml_data"]        = "ML & Dữ liệu";
        en_["nav_ml_data"]        = "ML & Dataset";
        vi_["nav_demo"]           = "Demo kịch bản";
        en_["nav_demo"]           = "Demo Scenarios";

        // --- Page 0: Dashboard ---
        vi_["pipe_s1_title"]      = "1. Tiếp nhận Giao dịch";
        en_["pipe_s1_title"]      = "1. Transaction Ingestion";
        vi_["pipe_s1_desc"]       = "Đầu vào giao dịch, thiết bị, IP & vị trí địa lý";
        en_["pipe_s1_desc"]       = "Incoming payment, device, IP & geo metadata";
        vi_["pipe_s2_title"]      = "2. Thẩm định Đa tầng";
        en_["pipe_s2_title"]      = "2. Multi-Layer Evaluation";
        vi_["pipe_s2_desc"]       = "60s Sliding Window + Blacklist + Native ML";
        en_["pipe_s2_desc"]       = "60s Sliding Window + Blacklist + Native ML";
        vi_["pipe_s3_title"]      = "3. Ra Quyết định";
        en_["pipe_s3_title"]      = "3. Decision Engine";

        vi_["kpi_total"]          = "Tổng giao dịch";
        en_["kpi_total"]          = "Total Transactions";
        vi_["kpi_approve"]        = "Được chấp nhận (APPROVE)";
        en_["kpi_approve"]        = "Approved (APPROVE)";
        vi_["kpi_review"]         = "Cần rà soát (REVIEW)";
        en_["kpi_review"]         = "Needs Review (REVIEW)";
        vi_["kpi_block"]          = "Bị chặn (BLOCK)";
        en_["kpi_block"]          = "Blocked (BLOCK)";

        vi_["chart_trend_title"]  = "Xu hướng giao dịch (Hợp lệ vs Đáng ngờ)";
        en_["chart_trend_title"]  = "Transaction Trend (Valid vs Suspicious)";
        vi_["chart_donut_title"]  = "Phân bố quyết định";
        en_["chart_donut_title"]  = "Decision Distribution";
        vi_["wave_live"]          = "Nhịp sóng (Live Wave)";
        en_["wave_live"]          = "Live Wave (Oscillating)";
        vi_["days_7"]             = "7 ngày qua";
        en_["days_7"]             = "Last 7 Days";
        vi_["days_30"]            = "30 ngày qua";
        en_["days_30"]            = "Last 30 Days";
        vi_["pulse_on"]           = "● Sóng động: BẬT";
        en_["pulse_on"]           = "● Live Pulse: ON";
        vi_["pulse_off"]          = "○ Sóng động: TẮT";
        en_["pulse_off"]          = "○ Live Pulse: OFF";
        vi_["stream_on"]          = "● Live Stream: BẬT";
        en_["stream_on"]          = "● Live Stream: ON";
        vi_["stream_off"]         = "○ Live Stream: TẮT";
        en_["stream_off"]         = "○ Live Stream: OFF";
        vi_["empty_recent"]       = "Không tìm thấy giao dịch nào khớp với bộ lọc hiện tại.";
        en_["empty_recent"]       = "No transactions match the current filter.";
        vi_["btn_clear_filter"]   = "Xóa bộ lọc";
        en_["btn_clear_filter"]   = "Clear Filter";

        vi_["recent_title"]       = "Giao dịch gần đây";
        en_["recent_title"]       = "Recent Transactions";
        vi_["recent_hint"]        = "Nhấn vào một dòng để xem phân tích chi tiết";
        en_["recent_hint"]        = "Click a row to inspect full risk breakdown";

        vi_["col_idx"]            = "#";
        en_["col_idx"]            = "#";
        vi_["col_tx_id"]          = "Mã giao dịch";
        en_["col_tx_id"]          = "Transaction ID";
        vi_["col_time"]           = "Thời gian";
        en_["col_time"]           = "Timestamp";
        vi_["col_amount"]         = "Số tiền ($)";
        en_["col_amount"]         = "Amount ($)";
        vi_["col_velocity"]       = "Tần suất (60s)";
        en_["col_velocity"]       = "Velocity (60s)";
        vi_["col_device"]         = "Rủi ro thiết bị";
        en_["col_device"]         = "Device Risk";
        vi_["col_ml_prob"]        = "Xác suất ML";
        en_["col_ml_prob"]        = "ML Prob";
        vi_["col_risk_score"]     = "Điểm rủi ro (0-100)";
        en_["col_risk_score"]     = "Risk Score (0-100)";
        vi_["col_decision"]       = "Quyết định";
        en_["col_decision"]       = "Decision";

        vi_["scen_bar_title"]     = "Kịch bản Demo nhanh";
        en_["scen_bar_title"]     = "Quick Demo Scenarios";
        vi_["scen_1_title"]       = "Kịch bản 1: Giao dịch bình thường";
        en_["scen_1_title"]       = "Scenario 1: Normal Payment";
        vi_["scen_1_sub"]         = "Alice • $45.00 • DEV_ALICE → APPROVE";
        en_["scen_1_sub"]         = "Alice • $45.00 • DEV_ALICE → APPROVE";
        vi_["scen_2_title"]       = "Kịch bản 2: Quẹt thẻ liên tục";
        en_["scen_2_title"]       = "Scenario 2: Rapid Card Velocity";
        vi_["scen_2_sub"]         = "Bob • Spam 60s (VelocityRule) → BLOCK";
        en_["scen_2_sub"]         = "Bob • 60s Burst (VelocityRule) → BLOCK";
        vi_["scen_3_title"]       = "Kịch bản 3: Số tiền lớn & IP/vị trí lạ";
        en_["scen_3_title"]       = "Scenario 3: High Amount & Foreign Geo";
        vi_["scen_3_sub"]         = "Charlie • $8,200.00 • Casino Paris → REVIEW";
        en_["scen_3_sub"]         = "Charlie • $8,200.00 • Casino Paris → REVIEW";

        // --- Right Panel ---
        vi_["rp_alerts_title"]    = "Cảnh báo ưu tiên";
        en_["rp_alerts_title"]    = "Priority Alerts";
        vi_["btn_view_all"]       = "Xem tất cả →";
        en_["btn_view_all"]       = "View All →";
        vi_["rp_rules_title"]     = "Bộ luật đang bật (4 Rules)";
        en_["rp_rules_title"]     = "Active Fraud Rules (4 Rules)";
        vi_["rp_ml_title"]        = "Trình dự báo ML (NativeMLPredictor)";
        en_["rp_ml_title"]        = "ML Predictor (NativeMLPredictor)";
        vi_["rp_ml_loaded"]       = "Đã nạp: data/model_weights.json";
        en_["rp_ml_loaded"]       = "Loaded: data/model_weights.json";

        // --- Page 1: Customers & Accounts ---
        vi_["p1_title"]           = "Giao dịch, Khách hàng & Tài khoản";
        en_["p1_title"]           = "Transactions, Customers & Accounts";
        vi_["p1_cust_table"]      = "Danh sách Khách hàng (CustomerDAL — data/customers.txt)";
        en_["p1_cust_table"]      = "Customer Directory (CustomerDAL — data/customers.txt)";
        vi_["p1_acct_table"]      = "Tài khoản liên kết (AccountDAL — data/accounts.txt)";
        en_["p1_acct_table"]      = "Linked Accounts (AccountDAL — data/accounts.txt)";
        vi_["btn_add_cust"]       = "+ Thêm Khách Hàng Mới";
        en_["btn_add_cust"]       = "+ Add New Customer";
        vi_["btn_open_acct"]      = "+ Mở Tài Khoản Mới Cho Khách Hàng";
        en_["btn_open_acct"]      = "+ Open Account for Customer";
        vi_["btn_toggle_kyc"]     = "Bật / Tắt Xác Thực KYC";
        en_["btn_toggle_kyc"]     = "Toggle KYC Verification";
        vi_["btn_change_tier"]    = "Đổi Hạng Rủi Ro";
        en_["btn_change_tier"]    = "Change Risk Tier";
        vi_["btn_deposit"]        = "Nạp Tiền (Deposit)";
        en_["btn_deposit"]        = "Deposit";
        vi_["btn_withdraw"]       = "Rút Tiền (Withdraw)";
        en_["btn_withdraw"]       = "Withdraw";
        vi_["btn_freeze"]         = "Đóng Băng TK (Freeze)";
        en_["btn_freeze"]         = "Freeze Account";
        vi_["btn_unfreeze"]       = "Mở Băng TK (Unfreeze)";
        en_["btn_unfreeze"]       = "Unfreeze Account";

        // --- Page 2: Risk Engine ---
        vi_["p2_title"]           = "Động cơ rủi ro & Hàng đợi ưu tiên";
        en_["p2_title"]           = "Risk Engine & Priority Review Queue";
        vi_["p2_sub"]             = "PriorityQueue<RiskAssessment> — Max-Heap sắp xếp theo Điểm Rủi Ro giảm dần";
        en_["p2_sub"]             = "PriorityQueue<RiskAssessment> — Max-Heap ordered by highest Risk Score";
        vi_["btn_override_ok"]    = "Ghi Đè Phê Duyệt";
        en_["btn_override_ok"]    = "Override & Approve";
        vi_["btn_confirm_fraud"]  = "Khẳng Định Gian Lận & Đóng Băng";
        en_["btn_confirm_fraud"]  = "Confirm Fraud & Freeze";
        vi_["btn_refresh_queue"]  = "Làm Mới Hàng Đợi";
        en_["btn_refresh_queue"]  = "Refresh Queue";
        vi_["p2_detail_title"]    = "Chi tiết Đánh giá Rủi ro (RiskAssessment)";
        en_["p2_detail_title"]    = "Risk Assessment Inspection";

        // --- Page 3: Blacklist ---
        vi_["p3_title"]           = "Quản lý Danh sách Đen & Luật Gian Lận";
        en_["p3_title"]           = "Blacklist & Fraud Rule Management";
        vi_["p3_sub"]             = "Dữ liệu đồng bộ trực tiếp với BlacklistRule & data/blacklist.txt (+50 điểm rủi ro)";
        en_["p3_sub"]             = "Synchronized with BlacklistRule & data/blacklist.txt (+50 risk points)";
        vi_["bl_type_ip"]         = "Địa chỉ IP độc hại";
        en_["bl_type_ip"]         = "Malicious IP Address";
        vi_["bl_type_card"]       = "Số thẻ bị rò rỉ";
        en_["bl_type_card"]       = "Compromised Card Number";
        vi_["bl_type_acc"]        = "Mã tài khoản (Account ID)";
        en_["bl_type_acc"]        = "Compromised Account ID";
        vi_["ph_bl_value"]        = "Nhập IP (vd: 185.220.101.99), Số thẻ hoặc Account ID (vd: ACC_003)";
        en_["ph_bl_value"]        = "Enter IP, Card Number, or Account ID (e.g. ACC_003)";
        vi_["btn_add_bl"]         = "Thêm Vào Danh Sách Đen";
        en_["btn_add_bl"]         = "Add To Blacklist";
        vi_["btn_remove_bl"]      = "Xóa Mục Đã Chọn";
        en_["btn_remove_bl"]      = "Remove Selected";
        vi_["bl_ip_table"]        = "Địa Chỉ IP Bị Chặn";
        en_["bl_ip_table"]        = "Blocked IP Addresses";
        vi_["bl_card_table"]      = "Số Thẻ Bị Chặn";
        en_["bl_card_table"]      = "Blocked Card Numbers";
        vi_["bl_acc_table"]       = "Tài Khoản Bị Chặn";
        en_["bl_acc_table"]       = "Blocked Account IDs";
        vi_["btn_custom_tx"]      = "+ Test Giao dịch Tùy chỉnh";
        en_["btn_custom_tx"]      = "+ Custom Tx Test";
        vi_["p3_policy_vel"]      = "Cấu hình VelocityRule";
        en_["p3_policy_vel"]      = "VelocityRule Threshold";
        vi_["p3_policy_amt"]      = "Cấu hình HighAmountRule";
        en_["p3_policy_amt"]      = "HighAmountRule Threshold";
        vi_["p3_policy_weights"]  = "Trọng số RiskPolicy (Tổng = 1.0)";
        en_["p3_policy_weights"]  = "RiskPolicy Weights (Sum = 1.0)";
        vi_["btn_apply_policy"]   = "Áp dụng vào Engine";
        en_["btn_apply_policy"]   = "Apply Engine Policy";
        vi_["btn_reload_ml"]      = "Nạp lại Model & CSV";
        en_["btn_reload_ml"]      = "Reload Model & CSV";

        // --- Page 4: ML & Dataset ---
        vi_["p4_title"]           = "Mô hình Học máy & Dữ liệu (NativeMLPredictor)";
        en_["p4_title"]           = "Machine Learning Model & Dataset (NativeMLPredictor)";
        vi_["p4_sub"]             = "Hồi quy Logistic viết thuần C++17 đọc trọng số từ data/model_weights.json (huấn luyện offline bằng python/train_model.py)";
        en_["p4_sub"]             = "Native C++17 Logistic Regression loading weights from data/model_weights.json (trained offline via python/train_model.py)";
    }

    Language lang_;
    QHash<QString, QString> vi_;
    QHash<QString, QString> en_;
};

#define TR(key) I18n::instance().trText(key)

#endif // EPFD_UI_I18N_H
