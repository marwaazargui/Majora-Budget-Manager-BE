#ifndef BUDGET_MANAGER_H
#define BUDGET_MANAGER_H

#include <map>
#include <string>

// Person 2: monthly and per-category budgets plus the warning logic.
class BudgetManager {
public:
    // Month must look like "2026-11"; amount must be > 0.
    bool setMonthlyBudget(const std::string& month, double amount);
    bool setCategoryBudget(const std::string& category, double amount);

    // Removing a budget (0 / "no budget" afterwards). Returns false if none existed.
    bool clearMonthlyBudget(const std::string& month);
    bool clearCategoryBudget(const std::string& category);

    double getMonthlyBudget(const std::string& month) const;   // 0 = not set
    double getCategoryBudget(const std::string& category) const;

    double calculateRemainingBudget(const std::string& month, double totalSpent) const;
    double calculateBudgetPercentage(const std::string& month, double totalSpent) const;

    // "No budget set" / "Budget under control" / "Warning: 80% of budget reached" /
    // "Budget exceeded!"  (the warning percentage can be changed, default 80)
    std::string checkBudgetStatus(const std::string& month, double totalSpent) const;

    bool isCategoryOverBudget(const std::string& category, double categorySpent) const;

    double getWarningThreshold() const { return warningThreshold; }
    bool setWarningThreshold(double percent);  // 1..99

    const std::map<std::string, double>& allMonthlyBudgets() const { return monthlyBudgets; }
    const std::map<std::string, double>& allCategoryBudgets() const { return categoryBudgets; }

private:
    std::map<std::string, double> monthlyBudgets;
    std::map<std::string, double> categoryBudgets;
    double warningThreshold = 80.0;
};

#endif
