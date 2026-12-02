#include "BudgetManager.h"

#include "Analytics.h"

#include <cmath>
#include <cstdio>

namespace {
bool goodAmount(double a) { return std::isfinite(a) && a > 0 && a <= 1000000000.0; }
}  // namespace

bool BudgetManager::setMonthlyBudget(const std::string& month, double amount) {
    if (!Analytics::isValidMonth(month) || !goodAmount(amount)) return false;
    monthlyBudgets[month] = amount;
    return true;
}

bool BudgetManager::setCategoryBudget(const std::string& category, double amount) {
    if (category.empty() || !goodAmount(amount)) return false;
    categoryBudgets[category] = amount;
    return true;
}

bool BudgetManager::clearMonthlyBudget(const std::string& month) {
    return monthlyBudgets.erase(month) > 0;
}

bool BudgetManager::clearCategoryBudget(const std::string& category) {
    return categoryBudgets.erase(category) > 0;
}

double BudgetManager::getMonthlyBudget(const std::string& month) const {
    auto it = monthlyBudgets.find(month);
    return it == monthlyBudgets.end() ? 0 : it->second;
}

double BudgetManager::getCategoryBudget(const std::string& category) const {
    auto it = categoryBudgets.find(category);
    return it == categoryBudgets.end() ? 0 : it->second;
}

double BudgetManager::calculateRemainingBudget(const std::string& month,
                                               double totalSpent) const {
    return getMonthlyBudget(month) - totalSpent;
}

double BudgetManager::calculateBudgetPercentage(const std::string& month,
                                                double totalSpent) const {
    double budget = getMonthlyBudget(month);
    if (budget <= 0) return 0;
    return totalSpent / budget * 100.0;
}

std::string BudgetManager::checkBudgetStatus(const std::string& month,
                                             double totalSpent) const {
    if (getMonthlyBudget(month) <= 0) return "No budget set";
    double percentage = calculateBudgetPercentage(month, totalSpent);
    if (percentage >= 100) return "Budget exceeded!";
    if (percentage >= warningThreshold) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Warning: %.0f%% of budget reached", warningThreshold);
        return buf;
    }
    return "Budget under control";
}

bool BudgetManager::isCategoryOverBudget(const std::string& category,
                                         double categorySpent) const {
    double budget = getCategoryBudget(category);
    if (budget <= 0) return false;
    return categorySpent > budget;
}

bool BudgetManager::setWarningThreshold(double percent) {
    if (!std::isfinite(percent) || percent < 1 || percent > 99) return false;
    warningThreshold = percent;
    return true;
}
