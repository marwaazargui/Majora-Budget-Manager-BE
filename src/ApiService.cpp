#include "ApiService.h"

#include "JsonUtil.h"
#include "Serializer.h"
#include "Validation.h"

#include <algorithm>
#include <cctype>

namespace {

ApiResult ok(int status, const std::string& body) {
    ApiResult r;
    r.status = status;
    r.body = body;
    return r;
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string param(const ApiService::Params& q, const std::string& key) {
    auto it = q.find(key);
    return it == q.end() ? "" : validation::trim(it->second);
}

bool parseInt(const std::string& text, int lo, int hi, int& out) {
    if (text.empty() || text.size() > 6) return false;
    for (char c : text)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    out = std::stoi(text);
    return out >= lo && out <= hi;
}

// Keeps charts stable: rows follow the category list order, unknown names last.
void orderLike(std::vector<CategorySpending>& rows, const std::vector<std::string>& order) {
    auto rank = [&](const std::string& name) {
        auto it = std::find(order.begin(), order.end(), name);
        return static_cast<std::size_t>(it - order.begin());
    };
    std::stable_sort(rows.begin(), rows.end(),
                     [&](const CategorySpending& a, const CategorySpending& b) {
                         return rank(a.category) < rank(b.category);
                     });
}

std::string get(const std::map<std::string, std::string>& m, const std::string& key) {
    auto it = m.find(key);
    return it == m.end() ? "" : it->second;
}

}  // namespace

// ------------------------------------------------------------ construction ----

ApiService::ApiService(const std::string& dataDir)
    : csv_(dataDir + "/expenses.csv"), settings_(dataDir) {
    std::string err;
    if (!settings_.loadCategories(categories_, err)) startupMessages_.push_back(err);
    if (!settings_.loadBudgets(budgets_, err)) startupMessages_.push_back(err);

    CsvManager::LoadResult loaded = csv_.load();
    for (const std::string& w : loaded.warnings) startupMessages_.push_back(w);
    if (!loaded.ok) {
        dataProblem_ = loaded.error;
        startupMessages_.push_back(loaded.error);
        startupMessages_.push_back("Changes are disabled so your file is not overwritten.");
    } else {
        expenses_.setExpenses(loaded.expenses);
        // Categories used in the CSV must exist, or the charts would miss them.
        for (const Expense& e : expenses_.getExpenses()) {
            if (!categories_.categoryExists(e.category) && categories_.addCategory(e.category))
                startupMessages_.push_back("Added category '" + e.category +
                                           "' found in expenses.csv");
        }
    }
}

ApiResult ApiService::error(int status, const std::string& message) {
    return ok(status, json::Object().str("error", message).dump());
}

// ----------------------------------------------------------------- helpers ----

bool ApiService::writable(ApiResult& err) const {
    if (dataProblem_.empty()) return true;
    err = error(503, "Data files are unreadable: " + dataProblem_);
    return false;
}

bool ApiService::resolveMonth(const Params& query, std::string& month, ApiResult& err) const {
    month = param(query, "month");
    if (month.empty()) {  // default: newest month that has data
        std::vector<std::string> all = analytics_.monthsWithExpenses(expenses_.getExpenses());
        month = all.empty() ? "" : all.front();
        return true;
    }
    if (!validation::isValidMonth(month)) {
        err = error(400, "month must look like 2026-11");
        return false;
    }
    return true;
}

bool ApiService::saveExpenses(const std::vector<Expense>& backup, ApiResult& err) {
    std::string why;
    if (csv_.save(expenses_.getExpenses(), why)) return true;
    expenses_.setExpenses(backup);  // undo, so memory and file stay in sync
    err = error(500, why);
    return false;
}

bool ApiService::saveSettings(ApiResult& err) {
    std::string why;
    if (!settings_.saveCategories(categories_, why) || !settings_.saveBudgets(budgets_, why)) {
        err = error(500, why);
        return false;
    }
    return true;
}

bool ApiService::readExpenseBody(const std::string& body, double& amount,
                                 std::string& category, std::string& description,
                                 std::string& date, ApiResult& err) const {
    std::map<std::string, std::string> f;
    std::string why;
    if (!json::parseFlatObject(body, f, why)) {
        err = error(400, "Invalid JSON: " + why);
        return false;
    }
    for (const char* key : {"amount", "category", "description", "date"}) {
        if (validation::trim(get(f, key)).empty()) {
            err = error(400, std::string("Missing field: ") + key);
            return false;
        }
    }
    if (!validation::parseAmount(get(f, "amount"), amount)) {
        err = error(400, "Amount must be a number");
        return false;
    }
    category = categories_.canonicalName(get(f, "category"));
    if (category.empty()) {
        err = error(400, "Unknown category '" + get(f, "category") + "'");
        return false;
    }
    description = get(f, "description");
    date = validation::trim(get(f, "date"));
    why = ExpenseManager::validate(amount, category, description, date);
    if (!why.empty()) {
        err = error(400, why);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- endpoints ----

ApiResult ApiService::health() {
    std::lock_guard<std::mutex> lock(mutex_);
    return ok(200, json::Object()
                       .str("status", dataProblem_.empty() ? "ok" : "degraded")
                       .integer("expenses", static_cast<long long>(expenses_.size()))
                       .dump());
}

ApiResult ApiService::listExpenses(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Expense> list = expenses_.getExpenses();

    const std::string month = param(q, "month");
    const std::string from = param(q, "from");
    const std::string to = param(q, "to");
    const std::string category = param(q, "category");
    const std::string search = lower(param(q, "search"));
    const std::string sort = param(q, "sort").empty() ? "date_desc" : param(q, "sort");

    if (!month.empty()) {
        if (!validation::isValidMonth(month)) return error(400, "month must look like 2026-11");
        list = analytics_.filterByMonth(list, month);
    }
    if (!from.empty() && !validation::isValidDate(from))
        return error(400, "from must be a date like 2026-11-01");
    if (!to.empty() && !validation::isValidDate(to))
        return error(400, "to must be a date like 2026-11-30");
    if (!from.empty() && !to.empty() && from > to)
        return error(400, "from must not be after to");
    list = analytics_.filterByDateRange(list, from, to);

    if (!category.empty()) {
        const std::string wanted = lower(category);
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [&](const Expense& e) { return lower(e.category) != wanted; }),
                   list.end());
    }
    if (!search.empty()) {
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [&](const Expense& e) {
                                      return lower(e.description).find(search) == std::string::npos;
                                  }),
                   list.end());
    }

    if (sort == "date_desc" || sort == "date_asc" || sort == "amount_desc" || sort == "amount_asc") {
        const bool newestFirst = sort != "date_asc";
        std::stable_sort(list.begin(), list.end(), [newestFirst](const Expense& a, const Expense& b) {
            if (a.date != b.date) return newestFirst ? a.date > b.date : a.date < b.date;
            return newestFirst ? a.id > b.id : a.id < b.id;
        });
        if (sort == "amount_desc") list = analytics_.sortByAmount(list, true);
        if (sort == "amount_asc") list = analytics_.sortByAmount(list, false);
    } else {
        return error(400, "sort must be date_desc, date_asc, amount_desc or amount_asc");
    }

    return ok(200, json::Object()
                       .integer("count", static_cast<long long>(list.size()))
                       .num("total", analytics_.calculateTotal(list))
                       .raw("expenses", serial::expenses(list))
                       .dump());
}

ApiResult ApiService::getExpense(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    const Expense* e = expenses_.findExpense(id);
    if (!e) return error(404, "Expense not found");
    return ok(200, serial::expense(*e));
}

ApiResult ApiService::createExpense(const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    double amount = 0;
    std::string category, description, date;
    if (!readExpenseBody(body, amount, category, description, date, err)) return err;

    const std::vector<Expense> backup = expenses_.getExpenses();
    OpResult r = expenses_.addExpense(amount, category, description, date);
    if (!r.ok) return error(400, r.message);
    if (!saveExpenses(backup, err)) return err;
    return ok(201, serial::expense(*expenses_.findExpense(r.id)));
}

ApiResult ApiService::updateExpense(int id, const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;
    if (!expenses_.findExpense(id)) return error(404, "Expense not found");

    double amount = 0;
    std::string category, description, date;
    if (!readExpenseBody(body, amount, category, description, date, err)) return err;

    const std::vector<Expense> backup = expenses_.getExpenses();
    OpResult r = expenses_.editExpense(id, amount, category, description, date);
    if (!r.ok) return error(400, r.message);
    if (!saveExpenses(backup, err)) return err;
    return ok(200, serial::expense(*expenses_.findExpense(id)));
}

ApiResult ApiService::deleteExpense(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    const std::vector<Expense> backup = expenses_.getExpenses();
    OpResult r = expenses_.deleteExpense(id);
    if (!r.ok) return error(404, r.message);
    if (!saveExpenses(backup, err)) return err;
    return ok(200, json::Object().integer("deleted", id).dump());
}

ApiResult ApiService::categoriesJson(int status) const {
    json::Array a;
    for (const std::string& c : categories_.getCategories()) a.str(c);
    return ok(status, json::Object().raw("categories", a.dump()).dump());
}

ApiResult ApiService::listCategories() {
    std::lock_guard<std::mutex> lock(mutex_);
    return categoriesJson(200);
}

ApiResult ApiService::addCategory(const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    std::map<std::string, std::string> f;
    std::string why;
    if (!json::parseFlatObject(body, f, why)) return error(400, "Invalid JSON: " + why);
    const std::string name = validation::trim(get(f, "name"));
    if (name.empty()) return error(400, "Missing field: name");
    if (categories_.categoryExists(name)) return error(409, "Category already exists");
    if (!categories_.addCategory(name))
        return error(400, "Category names must be 1-30 characters, without commas or quotes");
    if (!saveSettings(err)) return err;
    return categoriesJson(201);
}

ApiResult ApiService::removeCategory(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    const std::string name = categories_.canonicalName(param(q, "name"));
    if (name.empty()) return error(404, "Category not found");

    int inUse = 0;
    for (const Expense& e : expenses_.getExpenses())
        if (e.category == name) ++inUse;
    if (inUse > 0)
        return error(409, std::to_string(inUse) + " expense(s) still use '" + name +
                              "'. Change or delete them first.");
    if (categories_.getCategories().size() <= 1)
        return error(409, "At least one category must remain");

    categories_.removeCategory(name);
    budgets_.clearCategoryBudget(name);
    if (!saveSettings(err)) return err;
    return categoriesJson(200);
}

ApiResult ApiService::budgetJson(const std::string& month) const {
    const std::vector<Expense>& all = expenses_.getExpenses();
    const double spent = analytics_.calculateMonthlyTotal(all, month);
    const std::vector<CategorySpending> perCategory =
        analytics_.calculateCategorySpending(all, month);

    json::Array cats;
    for (const std::string& name : categories_.getCategories()) {
        double catSpent = 0;
        for (const CategorySpending& c : perCategory)
            if (c.category == name) catSpent = c.total;
        const double budget = budgets_.getCategoryBudget(name);
        cats.add(json::Object()
                     .str("category", name)
                     .num("budget", budget)
                     .num("spent", catSpent)
                     .num("percentUsed", budget > 0 ? catSpent / budget * 100.0 : 0.0, 1)
                     .boolean("over", budgets_.isCategoryOverBudget(name, catSpent)));
    }

    const double budget = budgets_.getMonthlyBudget(month);
    return ok(200, json::Object()
                       .str("month", month)
                       .boolean("hasBudget", budget > 0)
                       .num("budget", budget)
                       .num("spent", spent)
                       .num("remaining", budgets_.calculateRemainingBudget(month, spent))
                       .num("percentUsed", budgets_.calculateBudgetPercentage(month, spent), 1)
                       .str("status", budgets_.checkBudgetStatus(month, spent))
                       .raw("categories", cats.dump())
                       .dump());
}

ApiResult ApiService::getBudget(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string month;
    ApiResult err;
    if (!resolveMonth(q, month, err)) return err;
    return budgetJson(month);
}

ApiResult ApiService::setMonthlyBudget(const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    std::map<std::string, std::string> f;
    std::string why;
    if (!json::parseFlatObject(body, f, why)) return error(400, "Invalid JSON: " + why);
    const std::string month = validation::trim(get(f, "month"));
    if (!validation::isValidMonth(month)) return error(400, "month must look like 2026-11");
    double amount = 0;
    if (!validation::parseAmount(get(f, "amount"), amount) || amount < 0)
        return error(400, "amount must be a number (0 removes the budget)");

    if (amount == 0) budgets_.clearMonthlyBudget(month);
    else if (!budgets_.setMonthlyBudget(month, amount)) return error(400, "Invalid budget amount");
    if (!saveSettings(err)) return err;
    return budgetJson(month);
}

ApiResult ApiService::setCategoryBudget(const std::string& body) {
    std::lock_guard<std::mutex> lock(mutex_);
    ApiResult err;
    if (!writable(err)) return err;

    std::map<std::string, std::string> f;
    std::string why;
    if (!json::parseFlatObject(body, f, why)) return error(400, "Invalid JSON: " + why);
    const std::string category = categories_.canonicalName(get(f, "category"));
    if (category.empty()) return error(400, "Unknown category");
    double amount = 0;
    if (!validation::parseAmount(get(f, "amount"), amount) || amount < 0)
        return error(400, "amount must be a number (0 removes the budget)");

    if (amount == 0) budgets_.clearCategoryBudget(category);
    else if (!budgets_.setCategoryBudget(category, amount)) return error(400, "Invalid budget amount");
    if (!saveSettings(err)) return err;

    std::string month = validation::trim(get(f, "month"));
    if (month.empty()) {
        std::vector<std::string> all = analytics_.monthsWithExpenses(expenses_.getExpenses());
        month = all.empty() ? "" : all.front();
    } else if (!validation::isValidMonth(month)) {
        return error(400, "month must look like 2026-11");
    }
    return budgetJson(month);
}

ApiResult ApiService::months() {
    std::lock_guard<std::mutex> lock(mutex_);
    json::Array a;
    for (const std::string& m : analytics_.monthsWithExpenses(expenses_.getExpenses())) a.str(m);
    return ok(200, json::Object().raw("months", a.dump()).dump());
}

ApiResult ApiService::dashboard(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string month;
    ApiResult err;
    if (!resolveMonth(q, month, err)) return err;

    const std::vector<Expense>& all = expenses_.getExpenses();
    MonthlySummary s = analytics_.generateMonthlySummary(all, month);
    const std::string prev = Analytics::shiftMonth(month, -1);
    const double prevTotal = prev.empty() ? 0 : analytics_.calculateMonthlyTotal(all, prev);
    const double budget = budgets_.getMonthlyBudget(month);
    std::vector<CategorySpending> spending = analytics_.calculateCategorySpending(all, month);
    orderLike(spending, categories_.getCategories());

    return ok(200, json::Object()
                       .str("month", month)
                       .num("totalSpent", s.totalSpent)
                       .boolean("hasBudget", budget > 0)
                       .num("monthlyBudget", budget)
                       .num("remaining", budgets_.calculateRemainingBudget(month, s.totalSpent))
                       .num("percentUsed", budgets_.calculateBudgetPercentage(month, s.totalSpent), 1)
                       .str("budgetStatus", budgets_.checkBudgetStatus(month, s.totalSpent))
                       .integer("transactionCount", s.transactionCount)
                       .num("averageExpense", s.averageExpense)
                       .num("previousMonthTotal", prevTotal)
                       .num("changePercent", analytics_.percentChange(s.totalSpent, prevTotal), 1)
                       .str("biggestCategory", s.biggestCategory)
                       .num("biggestCategoryAmount", s.biggestCategoryAmount)
                       .raw("categories", serial::categorySpending(spending, s.totalSpent))
                       .raw("trend", serial::monthTotals(analytics_.calculateMonthlyTotals(all, month, 6)))
                       .dump());
}

ApiResult ApiService::categoryAnalytics(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string month;
    ApiResult err;
    if (!resolveMonth(q, month, err)) return err;

    const std::vector<Expense>& all = expenses_.getExpenses();
    const double total = analytics_.calculateMonthlyTotal(all, month);
    std::vector<CategorySpending> spending = analytics_.calculateCategorySpending(all, month);
    orderLike(spending, categories_.getCategories());
    return ok(200, json::Object()
                       .str("month", month)
                       .num("total", total)
                       .raw("categories", serial::categorySpending(spending, total))
                       .dump());
}

ApiResult ApiService::monthlyAnalytics(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    int count = 6;
    if (!param(q, "months").empty() && !parseInt(param(q, "months"), 1, 24, count))
        return error(400, "months must be a number from 1 to 24");

    std::string end = param(q, "end");
    if (end.empty()) {
        std::vector<std::string> all = analytics_.monthsWithExpenses(expenses_.getExpenses());
        end = all.empty() ? "" : all.front();
    } else if (!validation::isValidMonth(end)) {
        return error(400, "end must look like 2026-11");
    }
    return ok(200, json::Object()
                       .raw("months", serial::monthTotals(analytics_.calculateMonthlyTotals(
                                          expenses_.getExpenses(), end, count)))
                       .dump());
}

ApiResult ApiService::monthlyReport(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string month;
    ApiResult err;
    if (!resolveMonth(q, month, err)) return err;
    MonthlyReport report = reports_.monthlyReport(expenses_.getExpenses(), month);
    orderLike(report.categories, categories_.getCategories());
    return ok(200, serial::monthlyReport(report));
}

ApiResult ApiService::summaryReport() {
    std::lock_guard<std::mutex> lock(mutex_);
    return ok(200, serial::summaryReport(reports_.summaryReport(expenses_.getExpenses())));
}

ApiResult ApiService::exportCsv(const Params& q) {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::string month = param(q, "month");
    std::vector<Expense> list = expenses_.getExpenses();
    ApiResult r;
    if (!month.empty()) {
        if (!validation::isValidMonth(month)) return error(400, "month must look like 2026-11");
        list = analytics_.filterByMonth(list, month);
        r.filename = "expenses-" + month + ".csv";
    } else {
        r.filename = "expenses-all.csv";
    }
    std::stable_sort(list.begin(), list.end(),
                     [](const Expense& a, const Expense& b) { return a.date < b.date; });
    r.contentType = "text/csv; charset=utf-8";
    r.body = std::string("\xEF\xBB\xBF") + ReportManager::expensesCsv(list);  // BOM: Excel reads UTF-8
    return r;
}
