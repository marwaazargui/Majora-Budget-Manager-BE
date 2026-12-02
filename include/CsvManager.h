#ifndef CSV_MANAGER_H
#define CSV_MANAGER_H

#include "Expense.h"

#include <string>
#include <vector>

// Person 1: reads / writes expenses.csv using the rapidcsv library.
// File format (header required):  id,amount,category,description,date
class CsvManager {
public:
    explicit CsvManager(std::string path) : path_(std::move(path)) {}

    struct LoadResult {
        bool ok = true;                         // false = file exists but is unusable
        std::vector<Expense> expenses;          // valid rows only
        std::vector<std::string> warnings;      // skipped / suspicious rows
        std::string error;                      // set when ok == false
    };

    // A missing or empty file is NOT an error (first run): returns ok with no rows.
    LoadResult load() const;

    // Writes to "<path>.tmp" first, then renames, so a crash never leaves a half file.
    bool save(const std::vector<Expense>& expenses, std::string& error) const;

    const std::string& path() const { return path_; }

private:
    std::string path_;
};

#endif
