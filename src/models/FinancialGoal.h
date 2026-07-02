#pragma once
#include <string>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct Transaction {
    std::chrono::system_clock::time_point date;
    double amount;
    std::string note;

    json toJson() const {
        auto time_t = std::chrono::system_clock::to_time_t(date);
        return {
            {"date", time_t},
            {"amount", amount},
            {"note", note}
        };
    }

    static Transaction fromJson(const json& j) {
        Transaction t;
        t.date = std::chrono::system_clock::from_time_t(j["date"]);
        t.amount = j["amount"];
        t.note = j.value("note", "");
        return t;
    }
};

struct FinancialGoal {
    std::string id;
    std::string name;
    double targetAmount = 0;
    double currentAmount = 0;
    std::chrono::system_clock::time_point deadline;
    std::vector<Transaction> transactions;
    std::string currency = "₽";

    json toJson() const {
        json transactionsJson = json::array();
        for (const auto& t : transactions) {
            transactionsJson.push_back(t.toJson());
        }

        auto time_t = std::chrono::system_clock::to_time_t(deadline);
        return {
            {"id", id},
            {"name", name},
            {"targetAmount", targetAmount},
            {"currentAmount", currentAmount},
            {"deadline", time_t},
            {"transactions", transactionsJson},
            {"currency", currency}
        };
    }

    static FinancialGoal fromJson(const json& j) {
        FinancialGoal goal;
        goal.id = j["id"];
        goal.name = j["name"];
        goal.targetAmount = j["targetAmount"];
        goal.currentAmount = j["currentAmount"];
        goal.deadline = std::chrono::system_clock::from_time_t(j["deadline"]);
        goal.currency = j.value("currency", "₽");

        for (const auto& t : j["transactions"]) {
            goal.transactions.push_back(Transaction::fromJson(t));
        }
        return goal;
    }

    double getProgress() const {
        if (targetAmount == 0) return 0;
        return (currentAmount / targetAmount) * 100;
    }

    double getRemaining() const {
        return targetAmount - currentAmount;
    }

    double getMonthlyRequired(int monthsRemaining) const {
        if (monthsRemaining <= 0) return getRemaining();
        return getRemaining() / monthsRemaining;
    }
};