#include "SettingsStorage.h"

#include "Validation.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {

bool writeAtomic(const fs::path& target, const std::string& content, std::string& error) {
    try {
        if (target.has_parent_path()) fs::create_directories(target.parent_path());
        fs::path tmp = target;
        tmp += ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary);
            if (!out) {
                error = "Could not write " + tmp.string();
                return false;
            }
            out << content;
            if (!out) {
                error = "Could not write " + tmp.string();
                return false;
            }
        }
        std::error_code ec;
        fs::rename(tmp, target, ec);
        if (ec) {
            error = "Could not replace " + target.string() + ": " + ec.message();
            return false;
        }
        return true;
    } catch (const std::exception& e) {
        error = std::string("Could not write ") + target.string() + ": " + e.what();
        return false;
    }
}

std::vector<std::string> splitLine(const std::string& line) {
    std::vector<std::string> parts;
    std::string cell;
    std::stringstream ss(line);
    while (std::getline(ss, cell, ',')) parts.push_back(validation::trim(cell));
    return parts;
}

}  // namespace

bool SettingsStorage::loadCategories(CategoryManager& categories, std::string& error) const {
    fs::path file = fs::path(dir_) / "categories.csv";
    std::error_code ec;
    if (!fs::exists(file, ec)) return true;
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        error = "Could not read " + file.string();
        return false;
    }
    std::vector<std::string> names;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        line = validation::trim(line);
        if (first) {
            first = false;
            if (line == "category") continue;  // header
        }
        if (!line.empty()) names.push_back(line);
    }
    categories.setCategories(names);
    return true;
}

bool SettingsStorage::saveCategories(const CategoryManager& categories,
                                     std::string& error) const {
    std::string content = "category\n";
    for (const std::string& c : categories.getCategories()) content += c + "\n";
    return writeAtomic(fs::path(dir_) / "categories.csv", content, error);
}

bool SettingsStorage::loadBudgets(BudgetManager& budgets, std::string& error) const {
    fs::path file = fs::path(dir_) / "budgets.csv";
    std::error_code ec;
    if (!fs::exists(file, ec)) return true;
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        error = "Could not read " + file.string();
        return false;
    }
    std::string line;
    while (std::getline(in, line)) {
        std::vector<std::string> p = splitLine(line);
        if (p.size() != 3) continue;
        double amount = 0;
        if (!validation::parseAmount(p[2], amount)) continue;
        if (p[0] == "monthly") budgets.setMonthlyBudget(p[1], amount);
        else if (p[0] == "category") budgets.setCategoryBudget(p[1], amount);
    }
    return true;
}

bool SettingsStorage::saveBudgets(const BudgetManager& budgets, std::string& error) const {
    std::string content = "type,key,amount\n";
    char amount[64];
    for (const auto& kv : budgets.allMonthlyBudgets()) {
        std::snprintf(amount, sizeof amount, "%.2f", kv.second);
        content += "monthly," + kv.first + "," + amount + "\n";
    }
    for (const auto& kv : budgets.allCategoryBudgets()) {
        std::snprintf(amount, sizeof amount, "%.2f", kv.second);
        content += "category," + kv.first + "," + amount + "\n";
    }
    return writeAtomic(fs::path(dir_) / "budgets.csv", content, error);
}
