// Tests for Person 3: JsonUtil, ReportManager, ApiService (the API logic, no web server).
#include "ApiService.h"
#include "JsonUtil.h"
#include "ReportManager.h"
#include "test_util.h"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
using Params = ApiService::Params;

static bool has(const ApiResult& r, const std::string& needle) {
    return r.body.find(needle) != std::string::npos;
}

static void testJson() {
    CHECK(json::escape("a\"b\\c\nd") == "a\\\"b\\\\c\\nd");
    CHECK(json::number(12.5) == "12.50");
    CHECK(json::number(NAN) == "null");
    CHECK(json::Object().str("a", "x").integer("n", 3).boolean("t", true).dump() ==
          "{\"a\":\"x\",\"n\":3,\"t\":true}");
    CHECK(json::Array().str("a").str("b").dump() == "[\"a\",\"b\"]");

    std::map<std::string, std::string> m;
    std::string err;
    CHECK(json::parseFlatObject(
        R"({"amount": 12.5, "category":"Food","description":"Caf\u00e9 \"x\"","ok":true,"n":null})", m, err));
    CHECK(m["amount"] == "12.5");
    CHECK(m["description"] == "Caf\xC3\xA9 \"x\"");  // \u00e9 -> UTF-8
    CHECK(m["ok"] == "true" && m["n"].empty());
    CHECK(json::parseFlatObject("{}", m, err) && m.empty());
    CHECK(json::parseFlatObject("  { \"a\" : \"b\" }  ", m, err));

    CHECK(!json::parseFlatObject("", m, err));
    CHECK(!json::parseFlatObject("[1,2]", m, err));
    CHECK(!json::parseFlatObject("{\"a\":", m, err));
    CHECK(!json::parseFlatObject("{\"a\":\"b\"", m, err));
    CHECK(!json::parseFlatObject("{\"a\":\"b\"} trailing", m, err));
    CHECK(!json::parseFlatObject("{\"a\":{\"b\":1}}", m, err));
    CHECK(!json::parseFlatObject("{\"a\":0x10}", m, err));
    CHECK(!json::parseFlatObject("{\"a\":abc}", m, err));
    CHECK(!json::parseFlatObject("{\"a\":\"unterminated}", m, err));
    CHECK(!json::parseFlatObject("{a:1}", m, err));
}

static void testReports() {
    Analytics a;
    BudgetManager b;
    b.setMonthlyBudget("2026-11", 100);
    ReportManager rm(a, b);
    std::vector<Expense> e = {
        {1, 60, "Food", "Groceries, big", "2026-11-02"},
        {2, 30, "Bills", "=SUM(A1)", "2026-11-03"},
        {3, 10, "Food", "Snack", "2026-10-03"},
    };
    MonthlyReport m = rm.monthlyReport(e, "2026-11");
    CHECK_NEAR(m.totalExpenses, 90);
    CHECK(m.hasBudget);
    CHECK_NEAR(m.remaining, 10);
    CHECK_NEAR(m.percentUsed, 90);
    CHECK(m.biggestCategory == "Food");
    CHECK_NEAR(m.biggestCategoryAmount, 60);
    CHECK(m.transactionCount == 2);
    CHECK(m.status.rfind("Warning", 0) == 0);

    MonthlyReport none = rm.monthlyReport(e, "2030-01");
    CHECK(!none.hasBudget && none.transactionCount == 0);

    SummaryReport s = rm.summaryReport(e);
    CHECK_NEAR(s.totalSpent, 100);
    CHECK(s.transactionCount == 3 && s.monthCount == 2);
    CHECK(s.firstDate == "2026-10-03" && s.lastDate == "2026-11-03");
    CHECK(s.months.size() == 2 && s.months[0].month == "2026-10");  // oldest first
    CHECK(s.biggestExpenseDescription == "Groceries, big");
    SummaryReport empty = rm.summaryReport({});
    CHECK(empty.transactionCount == 0 && empty.biggestCategory == "No expenses");

    std::string csv = ReportManager::expensesCsv(e);
    CHECK(csv.find("\"Groceries, big\"") != std::string::npos);  // comma is quoted
    CHECK(csv.find("'=SUM(A1)") != std::string::npos);          // formula neutralised
    CHECK(ReportManager::monthlyReportCsv(m).find("Total Expenses,90.00") != std::string::npos);
}

static void seed(const std::string& dir) {
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream f(dir + "/expenses.csv");
    f << "id,amount,category,description,date\n"
         "1,12.50,Food,Lunch at cafe,2026-11-19\n"
         "2,4.00,Transport,Bus ticket,2026-11-18\n"
         "3,45.90,Shopping,New headphones,2026-11-17\n"
         "4,100.00,Bills,Electricity bill,2026-10-16\n"
         "5,20.00,Food,Dinner,2026-10-15\n";
}

static void testApi() {
    const std::string dir = (fs::temp_directory_path() / "api_test").string();
    seed(dir);
    ApiService api(dir);
    CHECK(api.startupMessages().empty());

    CHECK(has(api.health(), "\"status\":\"ok\""));

    // ---- list + filters
    ApiResult all = api.listExpenses({});
    CHECK(all.status == 200 && has(all, "\"count\":5"));
    CHECK(api.listExpenses({{"month", "2026-11"}}).body.find("\"count\":3") != std::string::npos);
    CHECK(has(api.listExpenses({{"from", "2026-11-18"}, {"to", "2026-11-18"}}), "\"count\":1"));
    CHECK(has(api.listExpenses({{"category", "food"}}), "\"count\":2"));   // case-insensitive
    CHECK(has(api.listExpenses({{"search", "DINNER"}}), "\"count\":1"));
    CHECK(has(api.listExpenses({{"month", "2026-11"}, {"category", "Food"}}), "\"count\":1"));
    CHECK(has(api.listExpenses({{"month", "2031-01"}}), "\"count\":0"));
    // sorting
    ApiResult byAmount = api.listExpenses({{"sort", "amount_desc"}});
    CHECK(byAmount.body.find("\"id\":4") < byAmount.body.find("\"id\":3"));
    ApiResult newest = api.listExpenses({});
    CHECK(newest.body.find("\"id\":1") < newest.body.find("\"id\":5"));
    // bad requests
    CHECK(api.listExpenses({{"month", "nov"}}).status == 400);
    CHECK(api.listExpenses({{"from", "2026-02-30"}}).status == 400);
    CHECK(api.listExpenses({{"from", "2026-12-01"}, {"to", "2026-11-01"}}).status == 400);
    CHECK(api.listExpenses({{"sort", "random"}}).status == 400);

    // ---- get one
    CHECK(api.getExpense(1).status == 200);
    CHECK(api.getExpense(999).status == 404);

    // ---- create
    ApiResult c = api.createExpense(
        R"({"amount":"7.25","category":"food","description":"Coffee","date":"2026-11-20"})");
    CHECK(c.status == 201 && has(c, "\"id\":6") && has(c, "\"category\":\"Food\""));  // canonical case
    CHECK(api.createExpense(R"({"amount":9,"category":"Food","description":"Tea","date":"2026-11-21"})").status == 201);
    CHECK(api.createExpense("not json").status == 400);
    CHECK(api.createExpense("").status == 400);
    CHECK(api.createExpense(R"({"amount":5,"category":"Food","description":"x"})").status == 400);  // no date
    CHECK(api.createExpense(R"({"amount":-5,"category":"Food","description":"x","date":"2026-11-21"})").status == 400);
    CHECK(api.createExpense(R"({"amount":"abc","category":"Food","description":"x","date":"2026-11-21"})").status == 400);
    CHECK(api.createExpense(R"({"amount":5,"category":"Nope","description":"x","date":"2026-11-21"})").status == 400);
    CHECK(api.createExpense(R"({"amount":5,"category":"Food","description":"x","date":"2026-02-31"})").status == 400);
    CHECK(has(api.health(), "\"expenses\":7"));

    // ---- update
    ApiResult u = api.updateExpense(6, R"({"amount":8,"category":"Bills","description":"Changed","date":"2026-11-22"})");
    CHECK(u.status == 200 && has(u, "\"description\":\"Changed\""));
    CHECK(api.updateExpense(999, R"({"amount":8,"category":"Bills","description":"x","date":"2026-11-22"})").status == 404);
    CHECK(api.updateExpense(6, R"({"amount":0,"category":"Bills","description":"x","date":"2026-11-22"})").status == 400);
    CHECK(has(api.getExpense(6), "\"amount\":8.00"));  // failed update changed nothing

    // ---- delete
    CHECK(api.deleteExpense(7).status == 200);
    CHECK(api.deleteExpense(7).status == 404);

    // ---- persistence: a new service on the same folder sees the changes
    {
        ApiService again(dir);
        CHECK(has(again.health(), "\"expenses\":6"));
        CHECK(has(again.getExpense(6), "\"description\":\"Changed\""));
    }

    // ---- categories
    CHECK(has(api.listCategories(), "\"Others\""));
    CHECK(api.addCategory(R"({"name":"Travel"})").status == 201);
    CHECK(api.addCategory(R"({"name":"travel"})").status == 409);
    CHECK(api.addCategory(R"({"name":""})").status == 400);
    CHECK(api.addCategory(R"({"name":"a,b"})").status == 400);
    CHECK(api.addCategory("junk").status == 400);
    CHECK(api.removeCategory({{"name", "Food"}}).status == 409);      // still in use
    CHECK(api.removeCategory({{"name", "Nothing"}}).status == 404);
    CHECK(api.removeCategory({{"name", "Travel"}}).status == 200);
    CHECK(!has(api.listCategories(), "Travel"));

    // ---- budget
    CHECK(has(api.getBudget({{"month", "2026-11"}}), "\"hasBudget\":false"));
    ApiResult b = api.setMonthlyBudget(R"({"month":"2026-11","amount":100})");
    CHECK(b.status == 200 && has(b, "\"budget\":100.00"));
    // Nov spending: 12.50 + 4 + 45.90 + 7.25(food->Bills 8.00) = 70.40
    CHECK(has(b, "\"spent\":70.40"));
    CHECK(has(b, "\"remaining\":29.60"));
    CHECK(has(b, "\"status\":\"Budget under control\""));
    CHECK(has(api.setMonthlyBudget(R"({"month":"2026-11","amount":80})"), "Warning"));
    CHECK(has(api.setMonthlyBudget(R"({"month":"2026-11","amount":50})"), "Budget exceeded!"));
    CHECK(api.setMonthlyBudget(R"({"month":"November","amount":50})").status == 400);
    CHECK(api.setMonthlyBudget(R"({"month":"2026-11","amount":-1})").status == 400);
    CHECK(api.setMonthlyBudget(R"({"month":"2026-11"})").status == 400);
    CHECK(has(api.setMonthlyBudget(R"({"month":"2026-11","amount":0})"), "\"hasBudget\":false"));

    ApiResult cb = api.setCategoryBudget(R"({"category":"shopping","amount":40,"month":"2026-11"})");
    CHECK(cb.status == 200 && has(cb, "\"over\":true"));  // 45.90 > 40
    CHECK(api.setCategoryBudget(R"({"category":"Nope","amount":40})").status == 400);
    CHECK(api.setCategoryBudget(R"({"category":"Food","amount":"x"})").status == 400);
    {
        ApiService again(dir);  // budgets persisted
        CHECK(has(again.getBudget({{"month", "2026-11"}}), "\"budget\":40.00"));
    }

    // ---- analytics
    ApiResult d = api.dashboard({{"month", "2026-11"}});
    CHECK(d.status == 200 && has(d, "\"totalSpent\":70.40") && has(d, "\"transactionCount\":4"));
    CHECK(has(d, "\"previousMonthTotal\":120.00"));  // Oct: 100 + 20
    CHECK(has(d, "\"biggestCategory\":\"Shopping\""));
    CHECK(d.body.find("\"trend\":[") != std::string::npos);
    // categories follow the category-list order (Food before Transport before Shopping)
    CHECK(d.body.find("\"category\":\"Food\"") < d.body.find("\"category\":\"Transport\""));
    CHECK(d.body.find("\"category\":\"Transport\"") < d.body.find("\"category\":\"Shopping\""));
    CHECK(api.dashboard({{"month", "bad"}}).status == 400);
    CHECK(has(api.dashboard({}), "\"month\":\"2026-11\""));  // defaults to newest month with data

    CHECK(has(api.categoryAnalytics({{"month", "2026-11"}}), "\"total\":70.40"));
    ApiResult mo = api.monthlyAnalytics({{"months", "3"}, {"end", "2026-11"}});
    CHECK(has(mo, "2026-09") && has(mo, "2026-11") && !has(mo, "2026-08"));
    CHECK(api.monthlyAnalytics({{"months", "0"}}).status == 400);
    CHECK(api.monthlyAnalytics({{"months", "99"}}).status == 400);
    CHECK(api.monthlyAnalytics({{"months", "abc"}}).status == 400);
    CHECK(api.monthlyAnalytics({{"end", "2026-99"}}).status == 400);
    CHECK(has(api.months(), "[\"2026-11\",\"2026-10\"]"));

    // ---- reports + export
    ApiResult mr = api.monthlyReport({{"month", "2026-11"}});
    CHECK(mr.status == 200 && has(mr, "\"type\":\"monthly\"") && has(mr, "\"transactionCount\":4"));
    CHECK(api.monthlyReport({{"month", "x"}}).status == 400);
    CHECK(has(api.summaryReport(), "\"type\":\"summary\""));
    ApiResult ex = api.exportCsv({{"month", "2026-11"}});
    CHECK(ex.status == 200 && ex.filename == "expenses-2026-11.csv");
    CHECK(ex.contentType.rfind("text/csv", 0) == 0);
    CHECK(ex.body.find("Date,Description,Category,Amount") != std::string::npos);
    CHECK(ex.body.find("2026-10") == std::string::npos);
    CHECK(api.exportCsv({{"month", "x"}}).status == 400);
    CHECK(api.exportCsv({}).filename == "expenses-all.csv");

    // ---- empty data folder works too (first run)
    const std::string fresh = dir + "_fresh";
    fs::remove_all(fresh);
    {
        ApiService empty(fresh);
        CHECK(has(empty.listExpenses({}), "\"count\":0"));
        CHECK(empty.dashboard({}).status == 200);
        CHECK(empty.summaryReport().status == 200);
        CHECK(empty.monthlyReport({}).status == 200);
        CHECK(has(empty.months(), "[]"));
        CHECK(empty.createExpense(R"({"amount":3,"category":"Food","description":"First","date":"2026-12-01"})").status == 201);
        CHECK(fs::exists(fresh + "/expenses.csv"));
    }
    fs::remove_all(fresh);

    // ---- a broken CSV is never overwritten
    {
        std::ofstream f(dir + "/expenses.csv");
        f << "this,is,not,our,format\n1,2,3,4,5\n";
    }
    {
        ApiService broken(dir);
        CHECK(!broken.startupMessages().empty());
        CHECK(has(broken.health(), "degraded"));
        CHECK(broken.createExpense(R"({"amount":3,"category":"Food","description":"x","date":"2026-12-01"})").status == 503);
        CHECK(broken.deleteExpense(1).status == 503);
        CHECK(broken.listExpenses({}).status == 200);  // reading still works
    }
    std::ifstream check(dir + "/expenses.csv");
    std::stringstream content;
    content << check.rdbuf();
    CHECK(content.str().find("this,is,not") != std::string::npos);

    fs::remove_all(dir);
}

int main() {
    testJson();
    testReports();
    testApi();
    return finishTests("test_person3");
}
