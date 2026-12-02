#ifndef API_SERVICE_H
#define API_SERVICE_H

#include "Analytics.h"
#include "BudgetManager.h"
#include "CategoryManager.h"
#include "CsvManager.h"
#include "ExpenseManager.h"
#include "ReportManager.h"
#include "SettingsStorage.h"

#include <map>
#include <mutex>
#include <string>
#include <vector>

struct ApiResult {
    int status = 200;
    std::string body;
    std::string contentType = "application/json";
    std::string filename;  // set => browser downloads the response as this file
};

// Person 3: every API endpoint's logic lives here (no web library involved), so
// it can be unit tested. server/main.cpp only maps Crow routes onto these methods.
class ApiService {
public:
    using Params = std::map<std::string, std::string>;  // query-string parameters

    explicit ApiService(const std::string& dataDir);

    // Problems found while loading files (bad CSV rows, unknown categories...).
    const std::vector<std::string>& startupMessages() const { return startupMessages_; }

    static ApiResult error(int status, const std::string& message);

    ApiResult health();

    ApiResult listExpenses(const Params& query);
    ApiResult getExpense(int id);
    ApiResult createExpense(const std::string& body);
    ApiResult updateExpense(int id, const std::string& body);
    ApiResult deleteExpense(int id);

    ApiResult listCategories();
    ApiResult addCategory(const std::string& body);
    ApiResult removeCategory(const Params& query);

    ApiResult getBudget(const Params& query);
    ApiResult setMonthlyBudget(const std::string& body);
    ApiResult setCategoryBudget(const std::string& body);

    ApiResult months();
    ApiResult dashboard(const Params& query);
    ApiResult categoryAnalytics(const Params& query);
    ApiResult monthlyAnalytics(const Params& query);

    ApiResult monthlyReport(const Params& query);
    ApiResult summaryReport();
    ApiResult exportCsv(const Params& query);

private:
    // helpers (caller must hold mutex_)
    bool resolveMonth(const Params& query, std::string& month, ApiResult& err) const;
    ApiResult budgetJson(const std::string& month) const;
    ApiResult categoriesJson(int status) const;
    bool readExpenseBody(const std::string& body, double& amount, std::string& category,
                         std::string& description, std::string& date, ApiResult& err) const;
    bool saveExpenses(const std::vector<Expense>& backup, ApiResult& err);
    bool saveSettings(ApiResult& err);
    bool writable(ApiResult& err) const;

    std::mutex mutex_;
    ExpenseManager expenses_;
    CategoryManager categories_;
    BudgetManager budgets_;
    Analytics analytics_;
    ReportManager reports_{analytics_, budgets_};
    CsvManager csv_;
    SettingsStorage settings_;
    std::vector<std::string> startupMessages_;
    std::string dataProblem_;  // non-empty => files unreadable, refuse to overwrite them
};

#endif
