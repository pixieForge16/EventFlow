#pragma once

#include "services/EventService.h"
#include "services/RegistrationService.h"
#include "services/ExpenseService.h"
#include <string>
#include <vector>

namespace eventflow {

struct EventReportSummary {
    int eventId;
    std::string title;
    std::string date;
    std::string status;
    int capacity;
    int registeredCount;
    int availableSeats;
    int attendedCount;
    int absentCount;
    double attendanceRate;       // 0.0 - 100.0 %
    long long totalRevenuePaise;
    long long totalExpensePaise;
    long long netBalancePaise;    // Revenue - Expense
};

class ReportService {
private:
    const EventService& eventService;
    const RegistrationService& regService;
    const ExpenseService& expenseService;

public:
    ReportService(const EventService& eventService,
                  const RegistrationService& regService,
                  const ExpenseService& expenseService);

    EventReportSummary generateEventSummary(int eventId) const;
    std::vector<EventReportSummary> generateAllSummaries() const;

    bool exportEventReportCsv(int eventId, const std::string& filePath, std::string& errorMessage) const;
    bool exportOverallReportCsv(const std::string& filePath, std::string& errorMessage) const;
};

} // namespace eventflow
