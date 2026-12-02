// Person 3: Crow web server. Every route only forwards to ApiService.
//
//   expense_server [--data <folder>] [--port <number>]
//
// Defaults: data folder "data", port 18080, listening on 127.0.0.1 only.

#include "ApiService.h"

#include <crow.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

ApiService::Params queryOf(const crow::request& req) {
    ApiService::Params p;
    for (const std::string& key : req.url_params.keys()) {
        if (const char* value = req.url_params.get(key)) p[key] = value;
    }
    return p;
}

crow::response reply(const ApiResult& r) {
    crow::response res(r.status, r.body);
    res.set_header("Content-Type", r.contentType);
    if (!r.filename.empty())
        res.set_header("Content-Disposition", "attachment; filename=\"" + r.filename + "\"");
    return res;
}

// Any unexpected exception becomes a clean JSON 500 instead of crashing the server.
template <class F>
crow::response safe(F&& handler) {
    try {
        return reply(handler());
    } catch (const std::exception& e) {
        std::cerr << "[error] " << e.what() << "\n";
    } catch (...) {
        std::cerr << "[error] unknown exception\n";
    }
    return reply(ApiService::error(500, "Internal server error"));
}

}  // namespace

int main(int argc, char** argv) {
    std::string dataDir = "data";
    int port = 18080;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) {
            dataDir = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else {
            std::cout << "Usage: expense_server [--data <folder>] [--port <number>]\n";
            return arg == "--help" ? 0 : 1;
        }
    }
    if (port < 1 || port > 65535) {
        std::cerr << "Invalid port\n";
        return 1;
    }

    ApiService api(dataDir);
    for (const std::string& m : api.startupMessages()) std::cerr << "[startup] " << m << "\n";

    crow::SimpleApp app;
    using M = crow::HTTPMethod;

    CROW_ROUTE(app, "/api/health")([&] { return safe([&] { return api.health(); }); });

    CROW_ROUTE(app, "/api/expenses").methods(M::GET, M::POST)([&](const crow::request& req) {
        return safe([&] {
            if (req.method == M::POST) return api.createExpense(req.body);
            return api.listExpenses(queryOf(req));
        });
    });

    CROW_ROUTE(app, "/api/expenses/<int>").methods(M::GET, M::PUT, M::DELETE)(
        [&](const crow::request& req, int id) {
            return safe([&] {
                if (req.method == M::PUT) return api.updateExpense(id, req.body);
                if (req.method == M::DELETE) return api.deleteExpense(id);
                return api.getExpense(id);
            });
        });

    CROW_ROUTE(app, "/api/categories").methods(M::GET, M::POST, M::DELETE)(
        [&](const crow::request& req) {
            return safe([&] {
                if (req.method == M::POST) return api.addCategory(req.body);
                if (req.method == M::DELETE) return api.removeCategory(queryOf(req));
                return api.listCategories();
            });
        });

    CROW_ROUTE(app, "/api/budget").methods(M::GET, M::PUT)([&](const crow::request& req) {
        return safe([&] {
            if (req.method == M::PUT) return api.setMonthlyBudget(req.body);
            return api.getBudget(queryOf(req));
        });
    });

    CROW_ROUTE(app, "/api/budget/category").methods(M::PUT)([&](const crow::request& req) {
        return safe([&] { return api.setCategoryBudget(req.body); });
    });

    CROW_ROUTE(app, "/api/months")([&] { return safe([&] { return api.months(); }); });

    CROW_ROUTE(app, "/api/dashboard")([&](const crow::request& req) {
        return safe([&] { return api.dashboard(queryOf(req)); });
    });

    CROW_ROUTE(app, "/api/analytics/categories")([&](const crow::request& req) {
        return safe([&] { return api.categoryAnalytics(queryOf(req)); });
    });

    CROW_ROUTE(app, "/api/analytics/monthly")([&](const crow::request& req) {
        return safe([&] { return api.monthlyAnalytics(queryOf(req)); });
    });

    CROW_ROUTE(app, "/api/reports/monthly")([&](const crow::request& req) {
        return safe([&] { return api.monthlyReport(queryOf(req)); });
    });

    CROW_ROUTE(app, "/api/reports/summary")([&] { return safe([&] { return api.summaryReport(); }); });

    CROW_ROUTE(app, "/api/reports/export")([&](const crow::request& req) {
        return safe([&] { return api.exportCsv(queryOf(req)); });
    });

    // Unknown URL (404) or wrong HTTP method (405): answer in JSON like everything else.
    CROW_CATCHALL_ROUTE(app)([](crow::response& res) {
        const int code = res.code == 405 ? 405 : 404;
        res.code = code;
        res.set_header("Content-Type", "application/json");
        res.body = code == 405 ? R"({"error":"Method not allowed"})" : R"({"error":"Not found"})";
        res.end();
    });

    std::cout << "Expense API running on http://127.0.0.1:" << port << "  (data: " << dataDir << ")\n";
    app.bindaddr("127.0.0.1").port(static_cast<std::uint16_t>(port)).multithreaded().run();
    return 0;
}
