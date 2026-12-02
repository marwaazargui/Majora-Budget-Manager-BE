#ifndef REPORT_MANAGER_H
#define REPORT_MANAGER_H

#include "Analytics.h"
#include "BudgetManager.h"
#include "Expense.h"

#include <string>
#include <vector>

// Person 3: builds the monthly report and the overall summary report.
struct MonthlyReport {
    std::string month;
    double totalExpenses = 0;
    bool hasBudget = false;
    double monthlyBudget = 0;
    double remaining = 0;
    double percentUsed = 0;
    std::string status;
    std::string biggestCategory;
    double biggestCategoryAmount = 0;
    int transactionCount = 0;
    double averageExpense = 0;
    std::vector<CategorySpending> categories;
};

struct SummaryReport {
    double totalSpent = 0;
    int transactionCount = 0;
    double averageExpense = 0;
    int monthCount = 0;                // months that have at least one expense
    std::string firstDate, lastDate;   // empty when there are no expenses
    std::string biggestCategory;
    double biggestCategoryAmount = 0;
    std::string biggestExpenseDescription;
    double biggestExpenseAmount = 0;
    std::vector<CategorySpending> categories;
    std::vector<MonthTotal> months;    // oldest first, only months with expenses
};

class ReportManager {
public:
    ReportManager(const Analytics& analytics, const BudgetManager& budgets)
        : analytics_(analytics), budgets_(budgets) {}

    MonthlyReport monthlyReport(const std::vector<Expense>& expenses,
                                const std::string& month) const;

    SummaryReport summaryReport(const std::vector<Expense>& expenses) const;

    // CSV text for download (Excel friendly).
    static std::string monthlyReportCsv(const MonthlyReport& report);
    static std::string expensesCsv(const std::vector<Expense>& expenses);

    // Quotes a cell when needed and neutralises spreadsheet formulas (=, +, -, @).
    static std::string csvCell(const std::string& text);

private:
    const Analytics& analytics_;
    const BudgetManager& budgets_;
};

#endif
