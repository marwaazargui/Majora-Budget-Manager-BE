#ifndef SERIALIZER_H
#define SERIALIZER_H

#include "Expense.h"
#include "ReportManager.h"

#include <string>
#include <vector>

// Person 3: turns C++ objects into JSON text for the React frontend.
namespace serial {

std::string expense(const Expense& e);
std::string expenses(const std::vector<Expense>& list);
std::string categorySpending(const std::vector<CategorySpending>& list, double total);
std::string monthTotals(const std::vector<MonthTotal>& list);
std::string monthlyReport(const MonthlyReport& r);
std::string summaryReport(const SummaryReport& r);

}  // namespace serial

#endif
