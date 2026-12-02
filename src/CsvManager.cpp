#include "CsvManager.h"

#include "ExpenseManager.h"
#include "Validation.h"

#include <rapidcsv.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

CsvManager::LoadResult CsvManager::load() const {
    LoadResult result;

    std::error_code ec;
    if (!fs::exists(path_, ec)) return result;                 // first run
    if (fs::file_size(path_, ec) == 0 && !ec) return result;   // empty file

    try {
        rapidcsv::Document doc(path_, rapidcsv::LabelParams(0, -1));

        const std::vector<std::string> cols = doc.GetColumnNames();
        auto indexOf = [&cols](const std::string& name) {
            for (std::size_t i = 0; i < cols.size(); ++i)
                if (validation::trim(cols[i]) == name) return static_cast<int>(i);
            return -1;
        };
        const int cId = indexOf("id"), cAmount = indexOf("amount"),
                  cCategory = indexOf("category"), cDesc = indexOf("description"),
                  cDate = indexOf("date");
        if (cId < 0 || cAmount < 0 || cCategory < 0 || cDesc < 0 || cDate < 0) {
            result.ok = false;
            result.error = "'" + path_ +
                           "' must have the header: id,amount,category,description,date";
            return result;
        }

        std::set<int> seenIds;
        const std::size_t rows = doc.GetRowCount();
        for (std::size_t i = 0; i < rows; ++i) {
            const std::size_t lineNo = i + 2;  // +1 header, +1 because lines start at 1
            const std::vector<std::string> row = doc.GetRow<std::string>(i);
            const std::size_t need = static_cast<std::size_t>(
                std::max({cId, cAmount, cCategory, cDesc, cDate}) + 1);
            if (row.size() < need) {
                result.warnings.push_back("Line " + std::to_string(lineNo) +
                                          ": too few columns, skipped");
                continue;
            }

            Expense e;
            double idValue = 0;
            if (!validation::parseAmount(row[cId], idValue) || idValue < 1 ||
                idValue != static_cast<int>(idValue)) {
                result.warnings.push_back("Line " + std::to_string(lineNo) +
                                          ": invalid id, skipped");
                continue;
            }
            e.id = static_cast<int>(idValue);
            if (!validation::parseAmount(row[cAmount], e.amount)) {
                result.warnings.push_back("Line " + std::to_string(lineNo) +
                                          ": invalid amount, skipped");
                continue;
            }
            e.category = validation::trim(row[cCategory]);
            e.description = validation::trim(row[cDesc]);
            e.date = validation::trim(row[cDate]);

            std::string why = ExpenseManager::validate(e.amount, e.category,
                                                       e.description, e.date);
            if (!why.empty()) {
                result.warnings.push_back("Line " + std::to_string(lineNo) + ": " + why +
                                          ", skipped");
                continue;
            }
            if (!seenIds.insert(e.id).second) {
                result.warnings.push_back("Line " + std::to_string(lineNo) +
                                          ": duplicate id " + std::to_string(e.id) +
                                          ", skipped");
                continue;
            }
            result.expenses.push_back(e);
        }
    } catch (const std::exception& ex) {
        result.ok = false;
        result.error = "Could not read '" + path_ + "': " + ex.what();
        result.expenses.clear();
    }
    return result;
}

bool CsvManager::save(const std::vector<Expense>& expenses, std::string& error) const {
    try {
        fs::path target(path_);
        if (target.has_parent_path()) fs::create_directories(target.parent_path());

        std::stringstream header("id,amount,category,description,date\n");
        rapidcsv::Document doc(header, rapidcsv::LabelParams(0, -1));

        for (const Expense& e : expenses) {
            char amount[64];
            std::snprintf(amount, sizeof amount, "%.2f", e.amount);
            doc.InsertRow<std::string>(
                doc.GetRowCount(),
                std::vector<std::string>{std::to_string(e.id), amount, e.category,
                                         e.description, e.date});
        }

        fs::path tmp = target;
        tmp += ".tmp";
        doc.Save(tmp.string());

        std::error_code ec;
        fs::rename(tmp, target, ec);
        if (ec) {
            error = "Could not replace '" + path_ + "': " + ec.message();
            return false;
        }
        return true;
    } catch (const std::exception& ex) {
        error = "Could not write '" + path_ + "': " + ex.what();
        return false;
    }
}
