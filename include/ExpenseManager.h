#ifndef EXPENSE_MANAGER_H
#define EXPENSE_MANAGER_H

#include "Expense.h"

#include <iostream>
#include <string>
#include <vector>

// Result of add / edit / delete. When ok == false, message says why.
struct OpResult {
    bool ok = false;
    std::string message;
    int id = 0;  // id of the expense that was added / edited / deleted
};

// Person 1: stores expenses in a std::vector and validates every change.
class ExpenseManager {
public:
    OpResult addExpense(double amount, const std::string& category,
                        const std::string& description, const std::string& date);

    OpResult editExpense(int id, double amount, const std::string& category,
                         const std::string& description, const std::string& date);

    OpResult deleteExpense(int id);

    const Expense* findExpense(int id) const;
    const std::vector<Expense>& getExpenses() const { return expenses_; }
    std::size_t size() const { return expenses_.size(); }

    // Replace everything (used after loading a CSV file). Recomputes next id.
    void setExpenses(std::vector<Expense> expenses);

    // Prints a formatted table (console UI / debugging).
    void displayExpenses(std::ostream& os = std::cout) const;

    // Returns "" when valid, otherwise a human readable reason.
    static std::string validate(double amount, const std::string& category,
                                const std::string& description,
                                const std::string& date);

private:
    std::vector<Expense> expenses_;
    int nextId_ = 1;
};

#endif
