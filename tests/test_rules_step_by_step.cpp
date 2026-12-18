#include <iostream>
#include <string>
#include "engine/rules/IFraudRule.h"
#include "engine/rules/DeviceRiskRule.h"
#include "engine/rules/VelocityRule.h"
#include "engine/rules/HighAmountRule.h"
#include "engine/rules/BlacklistRule.h"
#include "engine/NativeMLPredictor.h"
#include "bll/TransactionService.h"
#include "core/models/Transaction.h"
#include "core/models/Customer.h"
#include "core/models/Account.h"
#include "core/models/FraudAlert.h"

// Màu sắc ANSI cho console
#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_RED     "\033[31m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

void printHeader(const std::string& title) {
    std::cout << "\n" << COLOR_CYAN << COLOR_BOLD 
              << "========================================================\n"
              << "  " << title << "\n"
              << "========================================================\n" 
              << COLOR_RESET;
}

void printPass(const std::string& test_name) {
    std::cout << "  [" << COLOR_GREEN << "PASS" << COLOR_RESET << "] " << test_name << "\n";
}

void printFail(const std::string& test_name, const std::string& reason) {
    std::cout << "  [" << COLOR_RED << "FAIL" << COLOR_RESET << "] " << test_name 
              << " - Ly do: " << reason << "\n";
}

int main() {
    printHeader("KIEM THU BƯỚC 1 & 2.1: IFRAUD_RULE & DEVICE_RISK_RULE");

    int total_tests = 0;
    int passed_tests = 0;

    Customer dummy_customer("CUST_001", "Nguyen Van A", "a@gmail.com", "0901234567", Location());

    // -------------------------------------------------------------
    // TEST 1: Kiểm tra tính Đa hình (Polymorphism) qua IFraudRule*
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 1] Kiem tra con tro lop cha IFraudRule* (Strategy Pattern):" << COLOR_RESET << "\n";
    {
        IFraudRule* rule = new DeviceRiskRule(30.0);

        bool ok = true;
        if (rule->getId() != "RULE_004_DEVICE_RISK") {
            printFail("getId()", "Ky vong RULE_004_DEVICE_RISK nhung nhan duoc: " + rule->getId());
            ok = false;
        }
        if (rule->getCategory() != FraudRuleCategory::SUSPICIOUS_DEVICE) {
            printFail("getCategory()", "Category khong phai SUSPICIOUS_DEVICE");
            ok = false;
        }
        if (rule->getRiskContribution() != 30.0) {
            printFail("getRiskContribution()", "Ky vong 30.0");
            ok = false;
        }

        delete rule; // Kiem tra virtual destructor

        if (ok) {
            printPass("Lop con DeviceRiskRule ke thua va da hinh thanh cong tu IFraudRule");
            passed_tests++;
        }
    }

    // -------------------------------------------------------------
    // TEST 2: Giao dịch an toàn (Thiết bị thật, không root)
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 2] Kiem tra giao dich thuc hien tu Thiet bi An toan:" << COLOR_RESET << "\n";
    {
        Device safe_device("DEV_REAL_01", "192.168.1.10", "FINGERPRINT_OK", Location(), false, false);
        
        Transaction tx;
        tx.SetDevice(safe_device);

        DeviceRiskRule rule;
        FraudAlert alert;
        bool is_fraud = rule.evaluate(tx, dummy_customer, alert);

        if (!is_fraud) {
            printPass("Giao dich an toan khong kich hoat canh bao (evaluate tra ve false)");
            passed_tests++;
        } else {
            printFail("Thiet bi an toan", "evaluate() lai bao la gian lan!");
        }
    }

    // -------------------------------------------------------------
    // TEST 3: Giao dịch từ Máy ảo giả lập (Emulator / Virtual)
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 3] Kiem tra giao dich thuc hien tu May ao / Emulator:" << COLOR_RESET << "\n";
    {
        Device virtual_device("DEV_EMU_01", "10.0.2.15", "NOX_PLAYER_FP", Location(), true, false);
        
        Transaction tx;
        tx.SetDevice(virtual_device);

        DeviceRiskRule rule(35.0);
        FraudAlert alert;
        bool is_fraud = rule.evaluate(tx, dummy_customer, alert);

        if (is_fraud && alert.getCategory() == FraudRuleCategory::SUSPICIOUS_DEVICE && alert.getRiskContribution() == 35.0) {
            printPass("Phat hien chinh xac may ao gia lap (+35.0 diem)");
            std::cout << "         -> Ly do vi pham: \"" << alert.getReason() << "\"\n";
            passed_tests++;
        } else {
            printFail("May ao", "Khong bat duoc co virtual hoac thong tin alert sai lech!");
        }
    }

    // -------------------------------------------------------------
    // TEST 4: Giao dịch từ Thiết bị Hacker (Rooted / Compromised)
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 4] Kiem tra giao dich thuc hien tu Thiet bi Hacker (Root/Jailbreak):" << COLOR_RESET << "\n";
    {
        Device hacker_device("DEV_ROOT_01", "172.16.0.5", "MAGISK_ROOT_FP", Location(), false, true);
        
        Transaction tx;
        tx.SetDevice(hacker_device);

        DeviceRiskRule rule(30.0);
        FraudAlert alert;
        bool is_fraud = rule.evaluate(tx, dummy_customer, alert);

        if (is_fraud && alert.isCritical()) {
            printPass("Phat hien chinh xac thiet bi root/hacker o muc do nghiem trong CRITICAL");
            std::cout << "         -> Ly do vi pham: \"" << alert.getReason() << "\"\n";
            passed_tests++;
        } else {
            printFail("Thiet bi Hacker", "Khong danh dau muc CRITICAL cho thiet bi root!");
        }
    }

    // -------------------------------------------------------------
    // TEST 5: VelocityRule tach biet cua so 60s theo tung khach hang
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 5] VelocityRule per-customer isolation:" << COLOR_RESET << "\n";
    {
        VelocityRule vel(3, std::chrono::seconds(60), 30.0);
        Customer bob("CUST_BOB", "Bob", "b@x.com", "090", Location());
        Customer alice("CUST_ALICE", "Alice", "a@x.com", "091", Location());
        Timestamp now = std::chrono::system_clock::now();
        Device safeDev("D1", "1.1.1.1", false, false);
        Merchant mer("M1", "Shop", "5411", 1.0);
        FraudAlert alert;

        bool bob4Triggered = false;
        for (int i = 1; i <= 4; ++i) {
            Transaction t("TX_B_" + std::to_string(i), TransactionType::BUY, "CUST_BOB", "ACC_B",
                          20.0, "USD", Location(), safeDev, "4111", mer, now);
            bob4Triggered = vel.evaluate(t, bob, alert);
        }
        Transaction tAlice("TX_A_1", TransactionType::BUY, "CUST_ALICE", "ACC_A",
                           20.0, "USD", Location(), safeDev, "4111", mer, now);
        bool aliceTriggered = vel.evaluate(tAlice, alice, alert);

        if (bob4Triggered && !aliceTriggered) {
            printPass("VelocityRule kich hoat cho Bob (>3) va khong anh huong sang Alice");
            passed_tests++;
        } else {
            printFail("VelocityRule per-customer", "Bob/Alice isolation failed");
        }
    }

    // -------------------------------------------------------------
    // TEST 6: HighAmountRule multiplier_threshold
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 6] HighAmountRule multiplier_threshold (3x avg):" << COLOR_RESET << "\n";
    {
        HighAmountRule amtRule(3000.0, 3.0, 25.0);
        Customer cust("CUST_M", "Minh", "m@x.com", "092", Location());
        Device safeDev("D1", "1.1.1.1", false, false);
        Merchant mer("M1", "Shop", "5411", 1.0);
        FraudAlert alert;

        Transaction t1("TX_M1", TransactionType::BUY, "CUST_M", "ACC_M", 100.0, "USD", Location(), safeDev, "4111", mer);
        Transaction t2("TX_M2", TransactionType::BUY, "CUST_M", "ACC_M", 100.0, "USD", Location(), safeDev, "4111", mer);
        Transaction t3("TX_M3", TransactionType::BUY, "CUST_M", "ACC_M", 350.0, "USD", Location(), safeDev, "4111", mer);

        bool r1 = amtRule.evaluate(t1, cust, alert);
        bool r2 = amtRule.evaluate(t2, cust, alert);
        bool r3 = amtRule.evaluate(t3, cust, alert);
        if (!r1 && !r2 && r3) {
            printPass("HighAmountRule bat dung giao dich dot bien $350 (>= 3x $100)");
            passed_tests++;
        } else {
            printFail("HighAmountRule multiplier", "Did not trigger 3x spike");
        }
    }

    // -------------------------------------------------------------
    // TEST 7: BlacklistRule add/remove Account & IP
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 7] BlacklistRule add & remove:" << COLOR_RESET << "\n";
    {
        BlacklistRule bl(50.0);
        bl.addBlacklistedAccount("ACC_BAD");
        Transaction t("TX_BL", TransactionType::BUY, "CUST_1", "ACC_BAD", 50.0, "USD",
                      Location(), Device("D1", "1.2.3.4", false, false), "4111", Merchant());
        FraudAlert alert;
        bool blockedBefore = bl.evaluate(t, dummy_customer, alert);
        bool removed = bl.removeBlacklistedAccount("ACC_BAD");
        bool blockedAfter = bl.evaluate(t, dummy_customer, alert);

        if (blockedBefore && removed && !blockedAfter) {
            printPass("BlacklistRule chan dung ACC_BAD va go chan thanh cong");
            passed_tests++;
        } else {
            printFail("BlacklistRule remove", "Unexpected evaluate result");
        }
    }

    // -------------------------------------------------------------
    // TEST 8: NativeMLPredictor loadModel & TransactionService TOPUP/OTP
    // -------------------------------------------------------------
    total_tests++;
    std::cout << COLOR_YELLOW << "\n[Test 8] NativeMLPredictor & TransactionService TOPUP:" << COLOR_RESET << "\n";
    {
        NativeMLPredictor ml;
        ml.loadModel("data/model_weights.json");
        bool mlOk = (ml.getWeights().size() == 4);

        TransactionService svc("data");
        Customer c("CUST_T", "Test", "t@x.com", "090", Location("VN", "Da Nang", 16.0544, 108.2022), CustomerRiskTier::TRUSTED, true);
        Account acc("ACC_T", "CUST_T", 100.0, "USD");
        Transaction topup("TX_TOPUP_1", TransactionType::TOPUP, "CUST_T", "ACC_T", 250.0, "USD",
                          Location("VN", "Da Nang", 16.0544, 108.2022),
                          Device("D_T", "14.232.208.10", false, false), "COUNTER", Merchant());
        auto res = svc.processTransaction(topup, acc, c);
        if (mlOk && res.success && acc.getBalance() == 350.0) {
            printPass("NativeMLPredictor nap 4 trong so & TOPUP cong dung $250 -> $350");
            passed_tests++;
        } else {
            printFail("ML / TOPUP", "Balance or ML weight check failed");
        }
    }

    // -------------------------------------------------------------
    // TỔNG KẾT
    // -------------------------------------------------------------
    std::cout << "\n" << COLOR_CYAN << "--------------------------------------------------------" << COLOR_RESET << "\n";
    if (passed_tests == total_tests) {
        std::cout << COLOR_GREEN << COLOR_BOLD 
                  << "  >>> KET QUA: " << passed_tests << "/" << total_tests 
                  << " TEST PASS HOAN TOAN! SAN SANG CHO BƯỚC 2.2 <<<\n" 
                  << COLOR_RESET;
    } else {
        std::cout << COLOR_RED << COLOR_BOLD 
                  << "  >>> KET QUA: " << passed_tests << "/" << total_tests << " TEST PASS. VUI LONG KIEM TRA LAI! <<<\n" 
                  << COLOR_RESET;
    }
    std::cout << COLOR_CYAN << "========================================================\n" << COLOR_RESET << std::endl;

    return (passed_tests == total_tests) ? 0 : 1;
}

