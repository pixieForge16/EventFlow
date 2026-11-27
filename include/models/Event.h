#pragma once

#include <string>

namespace eventflow {

class Event {
private:
    int id;
    std::string title;
    std::string date;        // YYYY-MM-DD
    std::string venue;
    int capacity;
    long long feeInPaise;   // Stored as integer paise (1 INR = 100 paise)
    std::string status;      // "Active", "Cancelled"

public:
    Event();
    Event(int id, std::string title, std::string date, std::string venue,
          int capacity, long long feeInPaise, std::string status = "Active");

    int getId() const;
    const std::string& getTitle() const;
    const std::string& getDate() const;
    const std::string& getVenue() const;
    int getCapacity() const;
    long long getFeeInPaise() const;
    double getFeeInRupees() const;
    const std::string& getStatus() const;
    bool isActive() const;

    void setTitle(const std::string& title);
    void setDate(const std::string& date);
    void setVenue(const std::string& venue);
    void setCapacity(int capacity);
    void setFeeInPaise(long long feeInPaise);
    void setFeeInRupees(double rupees);
    void setStatus(const std::string& status);

    bool isValid() const;
};

} // namespace eventflow
