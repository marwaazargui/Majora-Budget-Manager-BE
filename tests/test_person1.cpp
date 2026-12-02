// Tests for Person 1: Validation, ExpenseManager, CsvManager.
#include "CsvManager.h"
#include "ExpenseManager.h"
#include "Validation.h"
#include "test_util.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

static void testValidation() {
    CHECK(validation::isValidDate("2026-11-19"));
    CHECK(validation::isValidDate("2024-02-29"));   // leap year
    CHECK(!validation::isValidDate("2026-02-29"));  // not a leap year
    CHECK(!validation::isValidDate("2026-13-01"));
    CHECK(!validation::isValidDate("2026-11-31"));
    CHECK(!validation::isValidDate("19-11-2026"));
    CHECK(!validation::isValidDate("2026-1-5"));
    CHECK(!validation::isValidDate(""));
    CHECK(validation::isValidMonth("2026-11"));
    CHECK(!validation::isValidMonth("2026-00"));
    CHECK(!validation::isValidMonth("2026/11"));
    CHECK(validation::isValidAmount(0.01));
    CHECK(!validation::isValidAmount(0));
    CHECK(!validation::isValidAmount(-5));
    CHECK(!validation::isValidAmount(1e12));
    double v = 0;
    CHECK(validation::parseAmount(" 12.50 ", v));
    CHECK_NEAR(v, 12.5);
    CHECK(!validation::parseAmount("12abc", v));
    CHECK(!validation::parseAmount("", v));
    CHECK(!validation::parseAmount("nan", v));
    CHECK(!validation::parseAmount("inf", v));
}

static void testExpenseManager() {
    ExpenseManager m;
    OpResult a = m.addExpense(12.5, "Food", "Lunch", "2026-11-19");
    CHECK(a.ok && a.id == 1);
    OpResult b = m.addExpense(4.0, "Transport", "Bus", "2026-11-19");
    CHECK(b.ok && b.id == 2);
    CHECK(m.size() == 2);

    // validation failures do not change anything
    CHECK(!m.addExpense(-1, "Food", "x", "2026-11-19").ok);
    CHECK(!m.addExpense(5, "", "x", "2026-11-19").ok);
    CHECK(!m.addExpense(5, "Food", "", "2026-11-19").ok);
    CHECK(!m.addExpense(5, "Food", "x", "2026-02-30").ok);
    CHECK(m.size() == 2);

    // amounts are rounded to cents, text is trimmed
    OpResult c = m.addExpense(10.005, "  Food ", "  Snack  ", "2026-11-20");
    CHECK(c.ok);
    CHECK(m.findExpense(c.id)->category == "Food");
    CHECK(m.findExpense(c.id)->description == "Snack");
    CHECK_NEAR(m.findExpense(c.id)->amount, 10.01);

    // edit
    CHECK(m.editExpense(1, 15.0, "Food", "Big lunch", "2026-11-18").ok);
    CHECK_NEAR(m.findExpense(1)->amount, 15.0);
    CHECK(m.findExpense(1)->date == "2026-11-18");
    CHECK(!m.editExpense(1, 0, "Food", "x", "2026-11-18").ok);  // invalid edit rejected
    CHECK_NEAR(m.findExpense(1)->amount, 15.0);                 // ...and unchanged
    CHECK(!m.editExpense(99, 5, "Food", "x", "2026-11-18").ok);

    // delete; ids are not reused
    CHECK(m.deleteExpense(2).ok);
    CHECK(!m.deleteExpense(2).ok);
    CHECK(m.findExpense(2) == nullptr);
    OpResult d = m.addExpense(1, "Food", "after delete", "2026-11-21");
    CHECK(d.id == 4);

    // display does not crash
    std::ostringstream os;
    m.displayExpenses(os);
    CHECK(os.str().find("Big lunch") != std::string::npos);
    ExpenseManager empty;
    std::ostringstream os2;
    empty.displayExpenses(os2);
    CHECK(os2.str().find("no expenses") != std::string::npos);

    // setExpenses recomputes next id
    ExpenseManager s;
    s.setExpenses({{7, 1.0, "Food", "x", "2026-01-01"}});
    CHECK(s.addExpense(2, "Food", "y", "2026-01-02").id == 8);
}

static void testCsv() {
    const std::string dir = (fs::temp_directory_path() / "expense_csv_test").string();
    fs::remove_all(dir);
    const std::string path = dir + "/sub/expenses.csv";  // folder does not exist yet

    CsvManager csv(path);

    // missing file = first run, not an error
    CsvManager::LoadResult first = csv.load();
    CHECK(first.ok && first.expenses.empty());

    // round trip, including awkward text (comma, quote)
    std::vector<Expense> in = {
        {1, 12.5, "Food", "Lunch, with \"friends\"", "2026-11-19"},
        {2, 4.0, "Transport", "Bus", "2026-11-19"},
        {5, 1234.56, "Bills", "Rent", "2026-11-01"}};
    std::string err;
    CHECK(csv.save(in, err));
    CHECK(fs::exists(path));
    CHECK(!fs::exists(path + ".tmp"));
    CsvManager::LoadResult out = csv.load();
    CHECK(out.ok);
    CHECK(out.expenses.size() == 3);
    if (out.expenses.size() == 3) {
        CHECK(out.expenses[0].description == "Lunch, with \"friends\"");
        CHECK_NEAR(out.expenses[2].amount, 1234.56);
        CHECK(out.expenses[2].id == 5);
    }

    // bad rows are skipped with warnings; good rows still load
    {
        std::ofstream f(path);
        f << "id,amount,category,description,date\n"
             "1,10.00,Food,Good row,2026-11-01\n"
             "2,abc,Food,Bad amount,2026-11-02\n"
             "3,5.00,Food,Bad date,2026-13-02\n"
             "1,7.00,Food,Duplicate id,2026-11-03\n"
             "x,7.00,Food,Bad id,2026-11-03\n"
             "4,-3.00,Food,Negative,2026-11-03\n"
             "5,8.00,Food\n"
             "6,9.00,Bills,Another good row,2026-11-04\n";
    }
    CsvManager::LoadResult messy = csv.load();
    CHECK(messy.ok);
    CHECK(messy.expenses.size() == 2);
    CHECK(messy.warnings.size() == 6);

    // wrong header = clear error, nothing loaded
    {
        std::ofstream f(path);
        f << "foo,bar\n1,2\n";
    }
    CsvManager::LoadResult bad = csv.load();
    CHECK(!bad.ok && !bad.error.empty() && bad.expenses.empty());

    // empty file is fine
    { std::ofstream f(path); }
    CHECK(csv.load().ok);

    // unwritable location reports an error instead of crashing
    // (a regular file used as a "folder" can never work, on any operating system)
    {
        std::ofstream blocker(dir + "/blocker.txt");
        blocker << "x";
    }
    CsvManager nowhere(dir + "/blocker.txt/expenses.csv");
    CHECK(!nowhere.save(in, err) && !err.empty());

    fs::remove_all(dir);
}

int main() {
    testValidation();
    testExpenseManager();
    testCsv();
    return finishTests("test_person1");
}
