#pragma once

#include "models/Expense.h"
#include "services/EventService.h"
#include "storage/CsvStorage.h"
#include <vector>
#include <string>

namespace eventflow {

class ExpenseService {
private:
    std::vector<Expense> expenses;
    EventService& eventService;
    CsvStorage& storage;
    int nextId;

    void updateNextId();

public:
    ExpenseService(EventService& eventService, CsvStorage& storage);

    bool load();
    bool save();

    int addExpense(int eventId, const std::string& category,
                   const std::string& description, long long amountInPaise,
                   const std::string& date, std::string& errorMessage);

    bool deleteExpense(int expenseId, std::string& errorMessage);

    const Expense* findExpenseById(int expenseId) const;
    std::vector<Expense> getExpensesForEvent(int eventId) const;
    std::vector<Expense> getAllExpenses() const;
    long long getTotalExpensesForEvent(int eventId) const;
    long long getOverallTotalExpenses() const;
    void sortExpensesByAmount(std::vector<Expense>& list, bool ascending = false) const;
};

} // namespace eventflow
