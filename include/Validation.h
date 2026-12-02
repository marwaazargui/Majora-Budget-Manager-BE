#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

// Input validation helpers (Person 1).
namespace validation {

std::string trim(const std::string& s);

// Real calendar date in YYYY-MM-DD form (checks leap years, month lengths).
bool isValidDate(const std::string& date);

// YYYY-MM
bool isValidMonth(const std::string& month);

// Finite, > 0 and not absurdly large.
bool isValidAmount(double amount);

// Parses a whole string as a number ("12.5"). Rejects "12abc", "", "nan", "inf".
bool parseAmount(const std::string& text, double& out);

}  // namespace validation

#endif
