#ifndef CATEGORY_MANAGER_H
#define CATEGORY_MANAGER_H

#include <string>
#include <vector>

// Person 2: the list of categories an expense can belong to.
// Names are compared ignoring upper/lower case ("food" == "Food").
class CategoryManager {
public:
    CategoryManager();

    // Fails on empty / duplicate / too long names or names containing , " or new lines.
    bool addCategory(const std::string& category);

    bool removeCategory(const std::string& category);

    bool categoryExists(const std::string& category) const;

    // Returns the stored spelling ("food" -> "Food") or "" if unknown.
    std::string canonicalName(const std::string& category) const;

    std::vector<std::string> getCategories() const;

    // Replace the whole list (used when loading from disk). Invalid / duplicate
    // names are ignored. An empty result falls back to the defaults.
    void setCategories(const std::vector<std::string>& categories);

    void displayCategories() const;

private:
    static bool isAllowedName(const std::string& name);
    std::vector<std::string> categories;
};

#endif
