
#include "ExpenseManager.h"
#include <iostream>

using namespace std;

ExpenseManager::ExpenseManager()
{
    count = 0;
}

void ExpenseManager::addExpense(Expense expense)
{
    if (count < 100)
    {
        expenses[count] = expense;
        count++;

        cout << "Expense added successfully!\n";
    }
    else
    {
        cout << "Expense list is full!\n";
    }
}

void ExpenseManager::editExpense(int index, Expense expense)
{
    if (index >= 0 && index < count)
    {
        expenses[index] = expense;

        cout << "Expense edited successfully!\n";
    }
    else
    {
        cout << "Invalid expense number!\n";
    }
}

void ExpenseManager::deleteExpense(int index)
{
    if (index >= 0 && index < count)
    {
        for (int i = index; i < count - 1; i++)
        {
            expenses[i] = expenses[i + 1];
        }

        count--;

        cout << "Expense deleted successfully!\n";
    }
    else
    {
        cout << "Invalid expense number!\n";
    }
}

void ExpenseManager::displayExpenses()
{
    if (count == 0)
    {
        cout << "No expenses found.\n";
    }
    else
    {
        for (int i = 0; i < count; i++)
        {
            cout << "\nExpense " << i + 1 << endl;
            cout << "Date: " << expenses[i].date << endl;
            cout << "Category: " << expenses[i].category << endl;
            cout << "Description: " << expenses[i].description << endl;
            cout << "Amount: " << expenses[i].amount << " EUR\n";
        }
    }
}

int ExpenseManager::getCount()
{
    return count;
}

Expense ExpenseManager::getExpense(int index)
{
    if (index >= 0 && index < count)
    {
        return expenses[index];
    }

    return Expense{};
}
