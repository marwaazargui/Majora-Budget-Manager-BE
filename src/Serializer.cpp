#include "Serializer.h"

#include "JsonUtil.h"

namespace serial {

std::string expense(const Expense& e) {
    return json::Object()
        .integer("id", e.id)
        .num("amount", e.amount)
        .str("category", e.category)
        .str("description", e.description)
        .str("date", e.date)
        .dump();
}

std::string expenses(const std::vector<Expense>& list) {
    json::Array a;
    for (const Expense& e : list) a.raw(expense(e));
    return a.dump();
}

std::string categorySpending(const std::vector<CategorySpending>& list, double total) {
    json::Array a;
    for (const CategorySpending& c : list)
        a.add(json::Object()
                  .str("category", c.category)
                  .num("total", c.total)
                  .num("percent", total > 0 ? c.total / total * 100.0 : 0.0, 1));
    return a.dump();
}

std::string monthTotals(const std::vector<MonthTotal>& list) {
    json::Array a;
    for (const MonthTotal& m : list)
        a.add(json::Object().str("month", m.month).num("total", m.total));
    return a.dump();
}

std::string monthlyReport(const MonthlyReport& r) {
    return json::Object()
        .str("type", "monthly")
        .str("month", r.month)
        .num("totalExpenses", r.totalExpenses)
        .boolean("hasBudget", r.hasBudget)
        .num("monthlyBudget", r.monthlyBudget)
        .num("remaining", r.remaining)
        .num("percentUsed", r.percentUsed, 1)
        .str("status", r.status)
        .str("biggestCategory", r.biggestCategory)
        .num("biggestCategoryAmount", r.biggestCategoryAmount)
        .integer("transactionCount", r.transactionCount)
        .num("averageExpense", r.averageExpense)
        .raw("categories", categorySpending(r.categories, r.totalExpenses))
        .dump();
}

std::string summaryReport(const SummaryReport& r) {
    return json::Object()
        .str("type", "summary")
        .num("totalSpent", r.totalSpent)
        .integer("transactionCount", r.transactionCount)
        .num("averageExpense", r.averageExpense)
        .integer("monthCount", r.monthCount)
        .str("firstDate", r.firstDate)
        .str("lastDate", r.lastDate)
        .str("biggestCategory", r.biggestCategory)
        .num("biggestCategoryAmount", r.biggestCategoryAmount)
        .str("biggestExpenseDescription", r.biggestExpenseDescription)
        .num("biggestExpenseAmount", r.biggestExpenseAmount)
        .raw("categories", categorySpending(r.categories, r.totalSpent))
        .raw("months", monthTotals(r.months))
        .dump();
}

}  // namespace serial
