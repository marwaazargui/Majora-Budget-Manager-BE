// Tests for Person 2: Analytics, CategoryManager, BudgetManager, SettingsStorage.
#include "Analytics.h"
#include "BudgetManager.h"
#include "CategoryManager.h"
#include "SettingsStorage.h"
#include "test_util.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::vector<Expense> sample() {
    return {
        {1, 12.50, "Food", "Lunch", "2026-11-19"},
        {2, 4.00, "Transport", "Bus", "2026-11-19"},
        {3, 45.90, "Shopping", "Jacket", "2026-11-18"},
        {4, 20.00, "Entertainment", "Cinema", "2026-11-18"},
        {5, 15.00, "Food", "Dinner", "2026-10-15"},
        {6, 100.00, "Bills", "Electricity", "2025-12-30"},
    };
}

static void testAnalytics() {
    Analytics a;
    auto e = sample();

    CHECK_NEAR(a.calculateTotal(e), 197.40);
    CHECK_NEAR(a.calculateTotal({}), 0);
    CHECK_NEAR(a.calculateMonthlyTotal(e, "2026-11"), 82.40);
    CHECK_NEAR(a.calculateMonthlyTotal(e, "2026-10"), 15.00);
    CHECK_NEAR(a.calculateMonthlyTotal(e, "2030-01"), 0);
    CHECK_NEAR(a.calculateAverage(e), 197.40 / 6);
    CHECK_NEAR(a.calculateAverage({}), 0);  // no divide by zero

    auto cats = a.calculateCategorySpending(e, "2026-11");
    CHECK(cats.size() == 4);
    CHECK(a.findBiggestCategory(e, "2026-11") == "Shopping");
    CHECK(a.findBiggestCategory(e, "2030-01") == "No expenses");

    auto all = a.calculateCategorySpendingAll(e);
    double foodAll = 0;
    for (auto& c : all) if (c.category == "Food") foodAll = c.total;
    CHECK_NEAR(foodAll, 27.50);

    MonthlySummary s = a.generateMonthlySummary(e, "2026-11");
    CHECK_NEAR(s.totalSpent, 82.40);
    CHECK_NEAR(s.averageExpense, 20.60);
    CHECK(s.transactionCount == 4);
    CHECK(s.biggestCategory == "Shopping");
    CHECK_NEAR(s.biggestCategoryAmount, 45.90);
    MonthlySummary none = a.generateMonthlySummary(e, "2030-01");
    CHECK(none.transactionCount == 0 && none.biggestCategory == "No expenses");

    auto desc = a.sortByAmount(e, true);
    CHECK_NEAR(desc.front().amount, 100.00);
    CHECK_NEAR(desc.back().amount, 4.00);
    auto asc = a.sortByAmount(e, false);
    CHECK_NEAR(asc.front().amount, 4.00);
    CHECK_NEAR(e[0].amount, 12.50);  // original untouched

    // month arithmetic
    CHECK(Analytics::shiftMonth("2026-01", -1) == "2025-12");
    CHECK(Analytics::shiftMonth("2026-11", 2) == "2027-01");
    CHECK(Analytics::shiftMonth("2026-11", 0) == "2026-11");
    CHECK(Analytics::shiftMonth("nonsense", 1) == "");
    CHECK(Analytics::isValidMonth("2026-11") && !Analytics::isValidMonth("2026-13"));

    // trend: 6 months ending Nov, oldest first, gaps are zero
    auto trend = a.calculateMonthlyTotals(e, "2026-11", 6);
    CHECK(trend.size() == 6);
    CHECK(trend.front().month == "2026-06" && trend.back().month == "2026-11");
    CHECK_NEAR(trend.back().total, 82.40);
    CHECK_NEAR(trend[4].total, 15.00);  // October
    CHECK_NEAR(trend[0].total, 0);
    auto crossYear = a.calculateMonthlyTotals(e, "2026-02", 3);
    CHECK(crossYear.front().month == "2025-12");
    CHECK_NEAR(crossYear.front().total, 100.00);
    CHECK(a.calculateMonthlyTotals(e, "bad", 6).empty());

    CHECK_NEAR(a.percentChange(112, 100), 12);
    CHECK_NEAR(a.percentChange(50, 0), 0);

    // filters
    CHECK(a.filterByMonth(e, "2026-11").size() == 4);
    CHECK(a.filterByDateRange(e, "2026-11-19", "2026-11-19").size() == 2);  // inclusive
    CHECK(a.filterByDateRange(e, "2026-11-01", "").size() == 4);
    CHECK(a.filterByDateRange(e, "", "2026-10-31").size() == 2);
    CHECK(a.filterByDateRange(e, "", "").size() == 6);

    auto months = a.monthsWithExpenses(e);
    CHECK(months.size() == 3 && months[0] == "2026-11" && months[2] == "2025-12");
}

static void testCategories() {
    CategoryManager c;
    CHECK(c.getCategories().size() == 7);
    CHECK(c.categoryExists("Food"));
    CHECK(c.categoryExists("food"));  // case-insensitive
    CHECK(c.canonicalName("  FOOD ") == "Food");
    CHECK(c.canonicalName("Nope") == "");
    CHECK(c.addCategory("Travel"));
    CHECK(!c.addCategory("travel"));   // duplicate ignoring case
    CHECK(!c.addCategory(""));
    CHECK(!c.addCategory("   "));
    CHECK(!c.addCategory("a,b"));      // would break the CSV files
    CHECK(!c.addCategory("say \"hi\""));
    CHECK(!c.addCategory(std::string(31, 'x')));
    CHECK(c.removeCategory("TRAVEL"));
    CHECK(!c.removeCategory("Travel"));
    CHECK(!c.categoryExists("Travel"));

    c.setCategories({"A", "a", "B", "bad,name", ""});
    CHECK(c.getCategories().size() == 2);
    c.setCategories({});  // falls back to defaults
    CHECK(c.getCategories().size() == 7);
}

static void testBudget() {
    BudgetManager b;
    CHECK(b.checkBudgetStatus("2026-11", 10) == "No budget set");
    CHECK(!b.setMonthlyBudget("2026-11", 0));
    CHECK(!b.setMonthlyBudget("2026-11", -5));
    CHECK(!b.setMonthlyBudget("November", 100));  // bad month format
    CHECK(b.setMonthlyBudget("2026-11", 200));

    CHECK_NEAR(b.getMonthlyBudget("2026-11"), 200);
    CHECK_NEAR(b.getMonthlyBudget("2026-12"), 0);
    CHECK_NEAR(b.calculateRemainingBudget("2026-11", 82.4), 117.6);
    CHECK_NEAR(b.calculateRemainingBudget("2026-11", 250), -50);
    CHECK_NEAR(b.calculateBudgetPercentage("2026-11", 100), 50);
    CHECK_NEAR(b.calculateBudgetPercentage("2026-12", 100), 0);

    CHECK(b.checkBudgetStatus("2026-11", 100) == "Budget under control");
    CHECK(b.checkBudgetStatus("2026-11", 160).rfind("Warning", 0) == 0);  // exactly 80%
    CHECK(b.checkBudgetStatus("2026-11", 199.99).rfind("Warning", 0) == 0);
    CHECK(b.checkBudgetStatus("2026-11", 200) == "Budget exceeded!");
    CHECK(b.checkBudgetStatus("2026-11", 500) == "Budget exceeded!");

    CHECK(b.setWarningThreshold(50));
    CHECK(b.checkBudgetStatus("2026-11", 100).rfind("Warning", 0) == 0);
    CHECK(!b.setWarningThreshold(0));
    CHECK(!b.setWarningThreshold(100));

    CHECK(b.setCategoryBudget("Food", 50));
    CHECK(!b.setCategoryBudget("", 50));
    CHECK(!b.setCategoryBudget("Food", 0));
    CHECK(!b.isCategoryOverBudget("Food", 50));   // equal is not over
    CHECK(b.isCategoryOverBudget("Food", 50.01));
    CHECK(!b.isCategoryOverBudget("Bills", 999));  // no budget set

    CHECK(b.clearCategoryBudget("Food"));
    CHECK(!b.clearCategoryBudget("Food"));
    CHECK(b.clearMonthlyBudget("2026-11"));
    CHECK(b.checkBudgetStatus("2026-11", 10) == "No budget set");
}

static void testStorage() {
    const std::string dir = (fs::temp_directory_path() / "settings_test").string();
    fs::remove_all(dir);
    SettingsStorage st(dir);
    std::string err;

    // nothing on disk yet: defaults stay, no error
    CategoryManager c0;
    BudgetManager b0;
    CHECK(st.loadCategories(c0, err) && c0.getCategories().size() == 7);
    CHECK(st.loadBudgets(b0, err) && b0.allMonthlyBudgets().empty());

    CategoryManager c;
    c.addCategory("Travel");
    c.removeCategory("Healthcare");
    BudgetManager b;
    b.setMonthlyBudget("2026-11", 1500);
    b.setCategoryBudget("Food", 400.5);
    CHECK(st.saveCategories(c, err));
    CHECK(st.saveBudgets(b, err));

    CategoryManager c2;
    BudgetManager b2;
    CHECK(st.loadCategories(c2, err));
    CHECK(st.loadBudgets(b2, err));
    CHECK(c2.categoryExists("Travel") && !c2.categoryExists("Healthcare"));
    CHECK_NEAR(b2.getMonthlyBudget("2026-11"), 1500);
    CHECK_NEAR(b2.getCategoryBudget("Food"), 400.5);

    // corrupt lines are skipped, good ones kept
    {
        std::ofstream f(dir + "/budgets.csv");
        f << "type,key,amount\nmonthly,2026-11,abc\nmonthly,2026-12,300\njunk\ncategory,Food,-4\n";
    }
    BudgetManager b3;
    CHECK(st.loadBudgets(b3, err));
    CHECK_NEAR(b3.getMonthlyBudget("2026-12"), 300);
    CHECK_NEAR(b3.getMonthlyBudget("2026-11"), 0);
    CHECK(b3.allCategoryBudgets().empty());

    fs::remove_all(dir);
}

int main() {
    testAnalytics();
    testCategories();
    testBudget();
    testStorage();
    return finishTests("test_person2");
}
