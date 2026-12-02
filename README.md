# Expense Tracker

C++ backend (Crow API + rapidcsv storage) with a React dashboard.

```
React website (Vite, :5173) --/api--> C++ server (Crow, :18080) --> data/expenses.csv
```

## Who built what

| Person | C++ files | What it does |
|---|---|---|
| 1 | `ExpenseManager`, `CsvManager`, `Validation` | add / edit / delete / display expenses, CSV save & load, input validation, file errors |
| 2 | `Analytics`, `BudgetManager`, `CategoryManager`, `SettingsStorage` | totals, monthly + category spending, biggest category, average, budgets and warnings, sorting, categories |
| 3 | `ApiService`, `ReportManager`, `Serializer`, `JsonUtil`, `server/main.cpp`, `frontend/` | API routes, JSON, monthly + summary reports, date filtering, React website |

## Requirements

- A C++17 compiler (Visual Studio 2022, GCC 9+ or Clang 10+)
- CMake 3.16+
- Git (CMake downloads rapidcsv, Crow and Asio the first time you configure, so you need internet once)
- Node.js 18+ (for the website)

## Build and test the C++ part

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Binaries end up in `build/bin/` (on Windows/Visual Studio: `build/bin/Release/`).
Skip the web server with `-DBUILD_SERVER=OFF`.

## Run the whole application

1. Optional demo data (28 transactions in Nov 2026 like the mock-ups):
   ```bash
   cp data/sample/*.csv data/        # Windows: copy data\sample\*.csv data\
   ```
2. Start the API from the repository root:
   ```bash
   ./build/bin/expense_server                 # Windows: build\bin\Release\expense_server.exe
   ```
   Options: `--data <folder>` (default `data`) and `--port <number>` (default `18080`).
3. Start the website in a second terminal:
   ```bash
   cd frontend
   npm install
   npm run dev
   ```
4. Open http://localhost:5173

Your own data is saved in `data/expenses.csv`, `data/categories.csv` and `data/budgets.csv`
(these are git-ignored; only `data/sample/` is committed).

## API

Every response is JSON (`{"error": "..."}` on problems) except the CSV export.
Months are `YYYY-MM`, dates `YYYY-MM-DD`. If `month` is left out, the newest month with data is used.

| Method & path | Purpose |
|---|---|
| `GET /api/health` | server status |
| `GET /api/expenses?month=&from=&to=&category=&search=&sort=` | list. `sort`: `date_desc` (default), `date_asc`, `amount_desc`, `amount_asc` |
| `GET /api/expenses/{id}` | one expense |
| `POST /api/expenses` | `{amount, category, description, date}` -> 201 |
| `PUT /api/expenses/{id}` | same body, replaces the expense |
| `DELETE /api/expenses/{id}` | delete |
| `GET /api/categories` | list |
| `POST /api/categories` | `{name}` |
| `DELETE /api/categories?name=` | refused (409) while expenses still use it |
| `GET /api/budget?month=` | monthly budget, spent, remaining, status, per-category budgets |
| `PUT /api/budget` | `{month, amount}` (0 removes the budget) |
| `PUT /api/budget/category` | `{category, amount, month}` (0 removes it) |
| `GET /api/months` | months that have expenses, newest first |
| `GET /api/dashboard?month=` | everything the dashboard shows |
| `GET /api/analytics/categories?month=` | spending per category |
| `GET /api/analytics/monthly?end=&months=` | totals for up to 24 months, oldest first |
| `GET /api/reports/monthly?month=` | monthly summary report |
| `GET /api/reports/summary` | overall summary report |
| `GET /api/reports/export?month=` | CSV download (all expenses if no month) |

Status codes: 200/201 ok, 400 invalid input, 404 unknown id/category/URL, 405 wrong method,
409 conflict (duplicate or category in use), 500 server/file error,
503 data files unreadable (changes are blocked so your file is never overwritten).

## Project layout

```
include/   headers (shared Expense.h)
src/       C++ modules (all built into the "core" library)
server/    Crow web server (main.cpp)
tests/     test_person1.cpp, test_person2.cpp, test_person3.cpp
frontend/  React + Vite website
data/      your data (git-ignored) and data/sample/
docs/      GITHUB_GUIDE.md
```

Contributing / uploading to GitHub: see [docs/GITHUB_GUIDE.md](docs/GITHUB_GUIDE.md).
