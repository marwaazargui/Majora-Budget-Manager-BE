#include "CategoryManager.h"

#include "Validation.h"

#include <algorithm>
#include <cctype>
#include <iostream>

namespace {
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::vector<std::string> defaultCategories() {
    return {"Food", "Transport", "Shopping", "Bills", "Entertainment", "Healthcare", "Others"};
}
}  // namespace

CategoryManager::CategoryManager() : categories(defaultCategories()) {}

bool CategoryManager::isAllowedName(const std::string& name) {
    if (name.empty() || name.size() > 30) return false;
    return name.find_first_of(",\"\r\n") == std::string::npos;
}

std::string CategoryManager::canonicalName(const std::string& category) const {
    const std::string wanted = lower(validation::trim(category));
    for (const std::string& c : categories)
        if (lower(c) == wanted) return c;
    return "";
}

bool CategoryManager::categoryExists(const std::string& category) const {
    return !canonicalName(category).empty();
}

bool CategoryManager::addCategory(const std::string& category) {
    const std::string name = validation::trim(category);
    if (!isAllowedName(name) || categoryExists(name)) return false;
    categories.push_back(name);
    return true;
}

bool CategoryManager::removeCategory(const std::string& category) {
    const std::string name = canonicalName(category);
    if (name.empty()) return false;
    categories.erase(std::find(categories.begin(), categories.end(), name));
    return true;
}

std::vector<std::string> CategoryManager::getCategories() const { return categories; }

void CategoryManager::setCategories(const std::vector<std::string>& list) {
    std::vector<std::string> cleaned;
    for (const std::string& raw : list) {
        const std::string name = validation::trim(raw);
        if (!isAllowedName(name)) continue;
        bool dup = false;
        for (const std::string& c : cleaned)
            if (lower(c) == lower(name)) dup = true;
        if (!dup) cleaned.push_back(name);
    }
    categories = cleaned.empty() ? defaultCategories() : cleaned;
}

void CategoryManager::displayCategories() const {
    std::cout << "\n--- Categories ---\n";
    for (std::size_t i = 0; i < categories.size(); ++i)
        std::cout << i + 1 << ". " << categories[i] << '\n';
}
