
#ifndef EXPENSEMANAGER_H
#define EXPENSEMANAGER_H

#include "Expense.h"

class ExpenseManager
{
private:
    Expense expenses[100];
    int count;

public:
    ExpenseManager();

    void addExpense(Expense expense);
    void editExpense(int index, Expense expense);
    void deleteExpense(int index);
    void displayExpenses();

    int getCount();
    Expense getExpense(int index);
};

#endif
#pragma once
