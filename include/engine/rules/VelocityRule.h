#pragma once
#include "engine/rules/IFraudRule.h"
#include "DSA/Deque.h"
#include <chrono>
#include <string>
#include <unordered_map>
class VelocityRule:public IFraudRule{
private:
    std::unordered_map<std::string, Deque<Timestamp>> customer_windows;
    int max_transactions;
    std::chrono::seconds window_duration;
    double risk_contribution;
public:
    explicit VelocityRule(int max_txs=5,std::chrono::seconds duration=std::chrono::seconds(60),double contribution=30.0);
    std::string getId() const override;
    std::string getName() const override;
    FraudRuleCategory getCategory() const override;
    double getRiskContribution() const override;
    bool evaluate(const Transaction& tx, const Customer& customer, FraudAlert& out_alert) override;
    void reset();

    int getMaxTransactions() const { return max_transactions; }
    void setMaxTransactions(int v) { max_transactions = v; }
    int getWindowSeconds() const { return static_cast<int>(window_duration.count()); }
    void setWindowSeconds(int sec) { window_duration = std::chrono::seconds(sec > 0 ? sec : 1); }
    void setRiskContribution(double v) { risk_contribution = v; }
};
