#include "models/Expense.h"
#include "utils/ValidationUtils.h"

namespace eventflow {

Expense::Expense()
    : id(0), eventId(0), category(""), description(""), amountInPaise(0), expenseDate("") {}

Expense::Expense(int id, int eventId, std::string category, std::string description,
                 long long amountInPaise, std::string expenseDate)
    : id(id), eventId(eventId), category(std::move(category)),
      description(std::move(description)), amountInPaise(amountInPaise),
      expenseDate(std::move(expenseDate)) {}

int Expense::getId() const { return id; }
int Expense::getEventId() const { return eventId; }
const std::string& Expense::getCategory() const { return category; }
const std::string& Expense::getDescription() const { return description; }
long long Expense::getAmountInPaise() const { return amountInPaise; }
double Expense::getAmountInRupees() const { return utils::paiseToRupees(amountInPaise); }
const std::string& Expense::getExpenseDate() const { return expenseDate; }

void Expense::setCategory(const std::string& cat) { category = cat; }
void Expense::setDescription(const std::string& desc) { description = desc; }
void Expense::setAmountInPaise(long long amount) { amountInPaise = amount; }
void Expense::setAmountInRupees(double rupees) { amountInPaise = utils::rupeesToPaise(rupees); }
void Expense::setExpenseDate(const std::string& date) { expenseDate = date; }

bool Expense::isValid() const {
    if (id <= 0 || eventId <= 0) return false;
    if (utils::trim(category).empty()) return false;
    if (amountInPaise < 0) return false;
    if (!utils::isValidDate(expenseDate)) return false;
    return true;
}

} // namespace eventflow
