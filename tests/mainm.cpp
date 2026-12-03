
#include <iostream>
#include <string>

#include "Expense.h"
#include "ExpenseManager.h"

using namespace std;

Expense inputExpense()
{
    Expense expense;

    cout << "Enter date: ";
    getline(cin, expense.date);

    cout << "Enter category: ";
    getline(cin, expense.category);

    cout << "Enter description: ";
    getline(cin, expense.description);

    cout << "Enter amount: ";
    cin >> expense.amount;

    cin.ignore(1000, '\n');

    return expense;
}

int main()
{
    ExpenseManager manager;
    int choice;

    do
    {
        cout << "\n===== FINANCIAL EXPENSE TRACKER =====\n";
        cout << "1. Add expense\n";
        cout << "2. Edit expense\n";
        cout << "3. Delete expense\n";
        cout << "4. Display expenses\n";
        cout << "5. Exit\n";

        cout << "\nChoose an option: ";
        cin >> choice;
        cin.ignore(1000, '\n');

        switch (choice)
        {
        case 1:
        {
            Expense expense = inputExpense();
            manager.addExpense(expense);
            break;
        }

        case 2:
        {
            manager.displayExpenses();

            cout << "\nEnter expense number to edit: ";
            int index;
            cin >> index;
            cin.ignore(1000, '\n');

            if (index >= 1 && index <= manager.getCount())
            {
                Expense expense = inputExpense();
                manager.editExpense(index - 1, expense);
            }
            else
            {
                cout << "Invalid expense number!\n";
            }

            break;
        }

        case 3:
        {
            manager.displayExpenses();

            cout << "\nEnter expense number to delete: ";
            int index;
            cin >> index;
            cin.ignore(1000, '\n');

            manager.deleteExpense(index - 1);
            break;
        }

        case 4:
        {
            manager.displayExpenses();
            break;
        }

        case 5:
        {
            cout << "Thank you for using the tracker!\n";
            break;
        }

        default:
        {
            cout << "Invalid option. Try again.\n";
        }
        }

    } while (choice != 5);

    return 0;
}
