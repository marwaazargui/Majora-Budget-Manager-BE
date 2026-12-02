#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "Expense.h"

#include <string>
#include <vector>

struct CategorySpending {
    std::string category;
    double total;
};

struct MonthTotal {
    std::string month;  // YYYY-MM
    double total;
};

struct MonthlySummary {
    double totalSpent;
    double averageExpense;
    int transactionCount;
    std::string biggestCategory;
    double biggestCategoryAmount;
};

// Person 2: all the maths. Month strings are "YYYY-MM", dates "YYYY-MM-DD".
class Analytics {
public:
    double calculateTotal(const std::vector<Expense>& expenses) const;

    double calculateMonthlyTotal(const std::vector<Expense>& expenses,
                                 const std::string& month) const;

    double calculateAverage(const std::vector<Expense>& expenses) const;

    // Spending per category for one month (order = first appearance).
    std::vector<CategorySpending> calculateCategorySpending(
        const std::vector<Expense>& expenses, const std::string& month) const;

    // Same, but over all expenses (used by the summary report).
    std::vector<CategorySpending> calculateCategorySpendingAll(
        const std::vector<Expense>& expenses) const;

    std::string findBiggestCategory(const std::vector<Expense>& expenses,
                                    const std::string& month) const;

    MonthlySummary generateMonthlySummary(const std::vector<Expense>& expenses,
                                          const std::string& month) const;

    std::vector<Expense> sortByAmount(const std::vector<Expense>& expenses,
                                      bool descending = true) const;

    // ---- added for the website ----

    // Totals for `count` months ending at `endMonth`, oldest first
    // (months without expenses are included with total 0).
    std::vector<MonthTotal> calculateMonthlyTotals(const std::vector<Expense>& expenses,
                                                   const std::string& endMonth,
                                                   int count) const;

    // (current - previous) / previous * 100. Returns 0 when previous <= 0.
    double percentChange(double current, double previous) const;

    std::vector<Expense> filterByMonth(const std::vector<Expense>& expenses,
                                       const std::string& month) const;

    // Inclusive range on YYYY-MM-DD. An empty bound means "no limit".
    std::vector<Expense> filterByDateRange(const std::vector<Expense>& expenses,
                                           const std::string& from,
                                           const std::string& to) const;

    // Every month that has at least one expense, newest first.
    std::vector<std::string> monthsWithExpenses(const std::vector<Expense>& expenses) const;

    // "2026-01" shifted by -1 -> "2025-12". Returns "" if month is invalid.
    static std::string shiftMonth(const std::string& month, int delta);
    static bool isValidMonth(const std::string& month);
};

#endif
