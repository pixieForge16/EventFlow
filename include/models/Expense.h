#pragma once

#include <string>

namespace eventflow {

class Expense {
private:
    int id;
    int eventId;
    std::string category;
    std::string description;
    long long amountInPaise; // Exact integer minor units
    std::string expenseDate; // YYYY-MM-DD

public:
    Expense();
    Expense(int id, int eventId, std::string category, std::string description,
            long long amountInPaise, std::string expenseDate);

    int getId() const;
    int getEventId() const;
    const std::string& getCategory() const;
    const std::string& getDescription() const;
    long long getAmountInPaise() const;
    double getAmountInRupees() const;
    const std::string& getExpenseDate() const;

    void setCategory(const std::string& cat);
    void setDescription(const std::string& desc);
    void setAmountInPaise(long long amount);
    void setAmountInRupees(double rupees);
    void setExpenseDate(const std::string& date);

    bool isValid() const;
};

} // namespace eventflow
