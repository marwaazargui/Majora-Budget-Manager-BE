#ifndef EXPENSE_H
#define EXPENSE_H

#include <string>

// Shared by every module (storage, analytics, API).
// date is always ISO format: YYYY-MM-DD
struct Expense {
    int id = 0;
    double amount = 0.0;
    std::string category;
    std::string description;
    std::string date;
};

#endif
