#ifndef SETTINGS_STORAGE_H
#define SETTINGS_STORAGE_H

#include "BudgetManager.h"
#include "CategoryManager.h"

#include <string>

// Person 2: keeps categories and budgets on disk so they survive a restart.
//   <dir>/categories.csv   header: category
//   <dir>/budgets.csv      header: type,key,amount   (type = monthly | category)
// A missing file is fine (defaults are kept). Bad lines are skipped.
class SettingsStorage {
public:
    explicit SettingsStorage(std::string dataDir) : dir_(std::move(dataDir)) {}

    bool loadCategories(CategoryManager& categories, std::string& error) const;
    bool saveCategories(const CategoryManager& categories, std::string& error) const;
    bool loadBudgets(BudgetManager& budgets, std::string& error) const;
    bool saveBudgets(const BudgetManager& budgets, std::string& error) const;

private:
    std::string dir_;
};

#endif
