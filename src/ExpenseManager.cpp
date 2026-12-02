#include "ExpenseManager.h"

#include "Validation.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
double roundCents(double v) { return std::round(v * 100.0) / 100.0; }
}  // namespace

std::string ExpenseManager::validate(double amount, const std::string& category,
                                     const std::string& description,
                                     const std::string& date) {
    if (!validation::isValidAmount(amount))
        return "Amount must be a number greater than 0";
    if (validation::trim(category).empty()) return "Category is required";
    if (validation::trim(category).size() > 30) return "Category is too long (max 30)";
    if (validation::trim(description).empty()) return "Description is required";
    if (validation::trim(description).size() > 100)
        return "Description is too long (max 100 characters)";
    if (!validation::isValidDate(date)) return "Date must be a real date in YYYY-MM-DD format";
    return "";
}

OpResult ExpenseManager::addExpense(double amount, const std::string& category,
                                    const std::string& description,
                                    const std::string& date) {
    OpResult r;
    std::string err = validate(amount, category, description, date);
    if (!err.empty()) {
        r.message = err;
        return r;
    }
    Expense e;
    e.id = nextId_++;
    e.amount = roundCents(amount);
    e.category = validation::trim(category);
    e.description = validation::trim(description);
    e.date = date;
    expenses_.push_back(e);
    r.ok = true;
    r.id = e.id;
    r.message = "Expense added";
    return r;
}

OpResult ExpenseManager::editExpense(int id, double amount, const std::string& category,
                                     const std::string& description,
                                     const std::string& date) {
    OpResult r;
    r.id = id;
    auto it = std::find_if(expenses_.begin(), expenses_.end(),
                           [id](const Expense& e) { return e.id == id; });
    if (it == expenses_.end()) {
        r.message = "Expense not found";
        return r;
    }
    std::string err = validate(amount, category, description, date);
    if (!err.empty()) {
        r.message = err;
        return r;
    }
    it->amount = roundCents(amount);
    it->category = validation::trim(category);
    it->description = validation::trim(description);
    it->date = date;
    r.ok = true;
    r.message = "Expense updated";
    return r;
}

OpResult ExpenseManager::deleteExpense(int id) {
    OpResult r;
    r.id = id;
    auto it = std::find_if(expenses_.begin(), expenses_.end(),
                           [id](const Expense& e) { return e.id == id; });
    if (it == expenses_.end()) {
        r.message = "Expense not found";
        return r;
    }
    expenses_.erase(it);
    r.ok = true;
    r.message = "Expense deleted";
    return r;
}

const Expense* ExpenseManager::findExpense(int id) const {
    for (const Expense& e : expenses_)
        if (e.id == id) return &e;
    return nullptr;
}

void ExpenseManager::setExpenses(std::vector<Expense> expenses) {
    expenses_ = std::move(expenses);
    int maxId = 0;
    for (const Expense& e : expenses_) maxId = std::max(maxId, e.id);
    nextId_ = maxId + 1;
}

void ExpenseManager::displayExpenses(std::ostream& os) const {
    if (expenses_.empty()) {
        os << "(no expenses)\n";
        return;
    }
    char line[256];
    std::snprintf(line, sizeof line, "%-5s %-12s %-15s %-30s %10s\n", "ID", "Date",
                  "Category", "Description", "Amount");
    os << line;
    for (const Expense& e : expenses_) {
        std::snprintf(line, sizeof line, "%-5d %-12s %-15s %-30.30s %10.2f\n", e.id,
                      e.date.c_str(), e.category.c_str(), e.description.c_str(), e.amount);
        os << line;
    }
}
