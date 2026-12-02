#include "Analytics.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <set>

namespace {
bool inMonth(const Expense& e, const std::string& month) {
    return e.date.size() >= 7 && e.date.compare(0, 7, month) == 0;
}
}  // namespace

bool Analytics::isValidMonth(const std::string& m) {
    if (m.size() != 7 || m[4] != '-') return false;
    for (int i : {0, 1, 2, 3, 5, 6})
        if (!std::isdigit(static_cast<unsigned char>(m[i]))) return false;
    int month = std::stoi(m.substr(5, 2));
    return month >= 1 && month <= 12;
}

std::string Analytics::shiftMonth(const std::string& month, int delta) {
    if (!isValidMonth(month)) return "";
    int year = std::stoi(month.substr(0, 4));
    int m = std::stoi(month.substr(5, 2));
    int index = year * 12 + (m - 1) + delta;
    if (index < 0) return "";
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d", index / 12, index % 12 + 1);
    return buf;
}

double Analytics::calculateTotal(const std::vector<Expense>& expenses) const {
    double total = 0;
    for (const Expense& e : expenses) total += e.amount;
    return total;
}

double Analytics::calculateMonthlyTotal(const std::vector<Expense>& expenses,
                                        const std::string& month) const {
    double total = 0;
    for (const Expense& e : expenses)
        if (inMonth(e, month)) total += e.amount;
    return total;
}

double Analytics::calculateAverage(const std::vector<Expense>& expenses) const {
    if (expenses.empty()) return 0;
    return calculateTotal(expenses) / static_cast<double>(expenses.size());
}

std::vector<CategorySpending> Analytics::calculateCategorySpending(
    const std::vector<Expense>& expenses, const std::string& month) const {
    return calculateCategorySpendingAll(filterByMonth(expenses, month));
}

std::vector<CategorySpending> Analytics::calculateCategorySpendingAll(
    const std::vector<Expense>& expenses) const {
    std::vector<CategorySpending> results;
    for (const Expense& e : expenses) {
        bool found = false;
        for (CategorySpending& item : results) {
            if (item.category == e.category) {
                item.total += e.amount;
                found = true;
                break;
            }
        }
        if (!found) results.push_back({e.category, e.amount});
    }
    return results;
}

std::string Analytics::findBiggestCategory(const std::vector<Expense>& expenses,
                                           const std::string& month) const {
    std::vector<CategorySpending> categories = calculateCategorySpending(expenses, month);
    if (categories.empty()) return "No expenses";
    CategorySpending biggest = categories[0];
    for (const CategorySpending& item : categories)
        if (item.total > biggest.total) biggest = item;
    return biggest.category;
}

MonthlySummary Analytics::generateMonthlySummary(const std::vector<Expense>& expenses,
                                                 const std::string& month) const {
    MonthlySummary summary{};
    std::vector<Expense> monthly = filterByMonth(expenses, month);

    summary.totalSpent = calculateTotal(monthly);
    summary.transactionCount = static_cast<int>(monthly.size());
    summary.averageExpense = calculateAverage(monthly);

    std::vector<CategorySpending> categories = calculateCategorySpendingAll(monthly);
    summary.biggestCategory = categories.empty() ? "No expenses" : categories[0].category;
    summary.biggestCategoryAmount = categories.empty() ? 0 : categories[0].total;
    for (const CategorySpending& item : categories) {
        if (item.total > summary.biggestCategoryAmount) {
            summary.biggestCategoryAmount = item.total;
            summary.biggestCategory = item.category;
        }
    }
    return summary;
}

std::vector<Expense> Analytics::sortByAmount(const std::vector<Expense>& expenses,
                                             bool descending) const {
    std::vector<Expense> sorted = expenses;
    std::stable_sort(sorted.begin(), sorted.end(),
                     [descending](const Expense& a, const Expense& b) {
                         return descending ? a.amount > b.amount : a.amount < b.amount;
                     });
    return sorted;
}

std::vector<MonthTotal> Analytics::calculateMonthlyTotals(
    const std::vector<Expense>& expenses, const std::string& endMonth, int count) const {
    std::vector<MonthTotal> totals;
    if (!isValidMonth(endMonth) || count <= 0) return totals;
    for (int i = count - 1; i >= 0; --i) {
        std::string m = shiftMonth(endMonth, -i);
        if (m.empty()) continue;
        totals.push_back({m, calculateMonthlyTotal(expenses, m)});
    }
    return totals;
}

double Analytics::percentChange(double current, double previous) const {
    if (previous <= 0) return 0;
    return (current - previous) / previous * 100.0;
}

std::vector<Expense> Analytics::filterByMonth(const std::vector<Expense>& expenses,
                                              const std::string& month) const {
    std::vector<Expense> out;
    for (const Expense& e : expenses)
        if (inMonth(e, month)) out.push_back(e);
    return out;
}

std::vector<Expense> Analytics::filterByDateRange(const std::vector<Expense>& expenses,
                                                  const std::string& from,
                                                  const std::string& to) const {
    std::vector<Expense> out;
    for (const Expense& e : expenses) {
        if (!from.empty() && e.date < from) continue;
        if (!to.empty() && e.date > to) continue;
        out.push_back(e);
    }
    return out;
}

std::vector<std::string> Analytics::monthsWithExpenses(
    const std::vector<Expense>& expenses) const {
    std::set<std::string, std::greater<std::string>> months;
    for (const Expense& e : expenses)
        if (e.date.size() >= 7 && isValidMonth(e.date.substr(0, 7)))
            months.insert(e.date.substr(0, 7));
    return std::vector<std::string>(months.begin(), months.end());
}
