#include "services/ExpenseService.h"
#include "utils/ValidationUtils.h"
#include <algorithm>

namespace eventflow {

ExpenseService::ExpenseService(EventService& eventService, CsvStorage& storage)
    : eventService(eventService), storage(storage), nextId(8001) {}

void ExpenseService::updateNextId() {
    int maxId = 8000;
    for (const auto& exp : expenses) {
        if (exp.getId() > maxId) maxId = exp.getId();
    }
    nextId = maxId + 1;
}

bool ExpenseService::load() {
    bool ok = storage.loadExpenses(expenses);
    updateNextId();
    return ok;
}

bool ExpenseService::save() {
    return storage.saveExpenses(expenses);
}

int ExpenseService::addExpense(int eventId, const std::string& category,
                               const std::string& description, long long amountInPaise,
                               const std::string& date, std::string& errorMessage) {
    if (!eventService.exists(eventId)) {
        errorMessage = "Error: Event with ID " + std::to_string(eventId) + " does not exist.";
        return -1;
    }
    std::string trimmedCat = utils::trim(category);
    if (trimmedCat.empty()) {
        errorMessage = "Expense category cannot be empty.";
        return -1;
    }
    if (amountInPaise < 0) {
        errorMessage = "Expense amount cannot be negative.";
        return -1;
    }
    std::string expDate = date;
    if (expDate.empty()) {
        expDate = utils::getCurrentDate();
    } else if (!utils::isValidDate(expDate)) {
        errorMessage = "Invalid date format. Expected YYYY-MM-DD.";
        return -1;
    }

    int id = nextId++;
    Expense exp(id, eventId, trimmedCat, utils::trim(description), amountInPaise, expDate);
    expenses.push_back(exp);

    if (!save()) {
        errorMessage = "Expense created in memory, but failed to write to disk.";
        return id;
    }

    errorMessage.clear();
    return id;
}

bool ExpenseService::deleteExpense(int expenseId, std::string& errorMessage) {
    auto it = std::find_if(expenses.begin(), expenses.end(),
                           [expenseId](const Expense& e) { return e.getId() == expenseId; });
    if (it == expenses.end()) {
        errorMessage = "Expense with ID " + std::to_string(expenseId) + " not found.";
        return false;
    }
    expenses.erase(it);
    save();
    return true;
}

const Expense* ExpenseService::findExpenseById(int expenseId) const {
    for (const auto& exp : expenses) {
        if (exp.getId() == expenseId) return &exp;
    }
    return nullptr;
}

std::vector<Expense> ExpenseService::getExpensesForEvent(int eventId) const {
    std::vector<Expense> result;
    for (const auto& exp : expenses) {
        if (exp.getEventId() == eventId) {
            result.push_back(exp);
        }
    }
    return result;
}

std::vector<Expense> ExpenseService::getAllExpenses() const {
    return expenses;
}

long long ExpenseService::getTotalExpensesForEvent(int eventId) const {
    long long total = 0;
    for (const auto& exp : expenses) {
        if (exp.getEventId() == eventId) {
            total += exp.getAmountInPaise();
        }
    }
    return total;
}

long long ExpenseService::getOverallTotalExpenses() const {
    long long total = 0;
    for (const auto& exp : expenses) {
        total += exp.getAmountInPaise();
    }
    return total;
}

void ExpenseService::sortExpensesByAmount(std::vector<Expense>& list, bool ascending) const {
    std::sort(list.begin(), list.end(), [ascending](const Expense& a, const Expense& b) {
        return ascending ? (a.getAmountInPaise() < b.getAmountInPaise())
                         : (a.getAmountInPaise() > b.getAmountInPaise());
    });
}

} // namespace eventflow
