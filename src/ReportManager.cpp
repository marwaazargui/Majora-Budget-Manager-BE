#include "ReportManager.h"

#include <algorithm>
#include <cstdio>
#include <map>

MonthlyReport ReportManager::monthlyReport(const std::vector<Expense>& expenses,
                                           const std::string& month) const {
    MonthlyReport r;
    r.month = month;
    MonthlySummary s = analytics_.generateMonthlySummary(expenses, month);
    r.totalExpenses = s.totalSpent;
    r.transactionCount = s.transactionCount;
    r.averageExpense = s.averageExpense;
    r.biggestCategory = s.biggestCategory;
    r.biggestCategoryAmount = s.biggestCategoryAmount;
    r.categories = analytics_.calculateCategorySpending(expenses, month);

    r.monthlyBudget = budgets_.getMonthlyBudget(month);
    r.hasBudget = r.monthlyBudget > 0;
    r.remaining = budgets_.calculateRemainingBudget(month, s.totalSpent);
    r.percentUsed = budgets_.calculateBudgetPercentage(month, s.totalSpent);
    r.status = budgets_.checkBudgetStatus(month, s.totalSpent);
    return r;
}

SummaryReport ReportManager::summaryReport(const std::vector<Expense>& expenses) const {
    SummaryReport r;
    r.totalSpent = analytics_.calculateTotal(expenses);
    r.transactionCount = static_cast<int>(expenses.size());
    r.averageExpense = analytics_.calculateAverage(expenses);
    r.categories = analytics_.calculateCategorySpendingAll(expenses);

    r.biggestCategory = "No expenses";
    for (const CategorySpending& c : r.categories) {
        if (c.total > r.biggestCategoryAmount) {
            r.biggestCategoryAmount = c.total;
            r.biggestCategory = c.category;
        }
    }

    for (const Expense& e : expenses) {
        if (r.firstDate.empty() || e.date < r.firstDate) r.firstDate = e.date;
        if (r.lastDate.empty() || e.date > r.lastDate) r.lastDate = e.date;
        if (e.amount > r.biggestExpenseAmount) {
            r.biggestExpenseAmount = e.amount;
            r.biggestExpenseDescription = e.description;
        }
    }

    std::vector<std::string> months = analytics_.monthsWithExpenses(expenses);  // newest first
    r.monthCount = static_cast<int>(months.size());
    for (auto it = months.rbegin(); it != months.rend(); ++it)
        r.months.push_back({*it, analytics_.calculateMonthlyTotal(expenses, *it)});
    return r;
}

std::string ReportManager::csvCell(const std::string& text) {
    std::string t = text;
    if (!t.empty() && (t[0] == '=' || t[0] == '+' || t[0] == '-' || t[0] == '@' ||
                       t[0] == '\t' || t[0] == '\r'))
        t = "'" + t;
    if (t.find_first_of(",\"\r\n") == std::string::npos) return t;
    std::string out = "\"";
    for (char c : t) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

static std::string money(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.2f", v);
    return buf;
}

std::string ReportManager::monthlyReportCsv(const MonthlyReport& r) {
    std::string out;
    out += "Monthly Summary," + csvCell(r.month) + "\n";
    out += "Total Expenses," + money(r.totalExpenses) + "\n";
    out += "Monthly Budget," + (r.hasBudget ? money(r.monthlyBudget) : std::string("not set")) + "\n";
    out += "Remaining," + (r.hasBudget ? money(r.remaining) : std::string("n/a")) + "\n";
    out += "Budget Status," + csvCell(r.status) + "\n";
    out += "Biggest Category," + csvCell(r.biggestCategory) + "\n";
    out += "Biggest Category Amount," + money(r.biggestCategoryAmount) + "\n";
    out += "Number of Transactions," + std::to_string(r.transactionCount) + "\n";
    out += "Average Expense," + money(r.averageExpense) + "\n";
    out += "\nCategory,Total\n";
    for (const CategorySpending& c : r.categories)
        out += csvCell(c.category) + "," + money(c.total) + "\n";
    return out;
}

std::string ReportManager::expensesCsv(const std::vector<Expense>& expenses) {
    std::string out = "Date,Description,Category,Amount\n";
    for (const Expense& e : expenses)
        out += csvCell(e.date) + "," + csvCell(e.description) + "," + csvCell(e.category) +
               "," + money(e.amount) + "\n";
    return out;
}
