#include "services/ReportService.h"
#include "utils/ValidationUtils.h"
#include <fstream>
#include <sstream>

namespace eventflow {

ReportService::ReportService(const EventService& eventService,
                             const RegistrationService& regService,
                             const ExpenseService& expenseService)
    : eventService(eventService), regService(regService), expenseService(expenseService) {}

EventReportSummary ReportService::generateEventSummary(int eventId) const {
    EventReportSummary summary{};
    summary.eventId = eventId;

    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        summary.title = "Unknown Event";
        return summary;
    }

    summary.title = ev->getTitle();
    summary.date = ev->getDate();
    summary.status = ev->getStatus();
    summary.capacity = ev->getCapacity();

    summary.registeredCount = regService.getActiveRegistrationCount(eventId);
    summary.availableSeats = summary.capacity - summary.registeredCount;
    if (summary.availableSeats < 0) summary.availableSeats = 0;

    summary.attendedCount = regService.getAttendedCount(eventId);
    summary.absentCount = summary.registeredCount - summary.attendedCount;
    if (summary.absentCount < 0) summary.absentCount = 0;

    if (summary.registeredCount > 0) {
        summary.attendanceRate = (static_cast<double>(summary.attendedCount) / summary.registeredCount) * 100.0;
    } else {
        summary.attendanceRate = 0.0;
    }

    summary.totalRevenuePaise = summary.registeredCount * ev->getFeeInPaise();
    summary.totalExpensePaise = expenseService.getTotalExpensesForEvent(eventId);
    summary.netBalancePaise = summary.totalRevenuePaise - summary.totalExpensePaise;

    return summary;
}

std::vector<EventReportSummary> ReportService::generateAllSummaries() const {
    std::vector<EventReportSummary> list;
    auto allEvents = eventService.getAllEvents(true);
    for (const auto& ev : allEvents) {
        list.push_back(generateEventSummary(ev.getId()));
    }
    return list;
}

bool ReportService::exportEventReportCsv(int eventId, const std::string& filePath, std::string& errorMessage) const {
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        errorMessage = "Event ID not found.";
        return false;
    }

    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Cannot open output file: " + filePath;
        return false;
    }

    auto summary = generateEventSummary(eventId);

    out << "--- EVENT REPORT SUMMARY ---\n";
    out << "Event ID," << summary.eventId << "\n";
    out << "Title," << utils::escapeCsvField(summary.title) << "\n";
    out << "Date," << summary.date << "\n";
    out << "Status," << summary.status << "\n";
    out << "Capacity," << summary.capacity << "\n";
    out << "Registered," << summary.registeredCount << "\n";
    out << "Available Seats," << summary.availableSeats << "\n";
    out << "Attended," << summary.attendedCount << "\n";
    out << "Absent," << summary.absentCount << "\n";
    out << "Attendance Rate %," << summary.attendanceRate << "\n";
    out << "Total Revenue (INR)," << utils::formatCurrency(summary.totalRevenuePaise) << "\n";
    out << "Total Expenses (INR)," << utils::formatCurrency(summary.totalExpensePaise) << "\n";
    out << "Net Balance (INR)," << utils::formatCurrency(summary.netBalancePaise) << "\n\n";

    out << "--- PARTICIPANT REGISTRATIONS ---\n";
    out << "Registration ID,Participant Name,Email,Phone,Attended,Registered On\n";
    auto regs = regService.getRegistrationsForEvent(eventId);
    for (const auto& r : regs) {
        const Participant* p = regService.findParticipantById(r.getParticipantId());
        out << r.getId() << ","
            << (p ? utils::escapeCsvField(p->getName()) : "Unknown") << ","
            << (p ? utils::escapeCsvField(p->getEmail()) : "") << ","
            << (p ? utils::escapeCsvField(p->getPhone()) : "") << ","
            << (r.isAttended() ? "YES" : "NO") << ","
            << r.getRegisteredOn() << "\n";
    }

    out << "\n--- EXPENSES ---\n";
    out << "Expense ID,Category,Description,Amount (INR),Expense Date\n";
    auto exps = expenseService.getExpensesForEvent(eventId);
    for (const auto& exp : exps) {
        out << exp.getId() << ","
            << utils::escapeCsvField(exp.getCategory()) << ","
            << utils::escapeCsvField(exp.getDescription()) << ","
            << utils::formatCurrency(exp.getAmountInPaise()) << ","
            << exp.getExpenseDate() << "\n";
    }

    return true;
}

bool ReportService::exportOverallReportCsv(const std::string& filePath, std::string& errorMessage) const {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        errorMessage = "Cannot open output file: " + filePath;
        return false;
    }

    out << "Event ID,Title,Date,Status,Capacity,Registered,Seats Left,Attended,Absent,Attendance Rate %,Revenue (INR),Expenses (INR),Net Balance (INR)\n";
    auto summaries = generateAllSummaries();
    for (const auto& s : summaries) {
        out << s.eventId << ","
            << utils::escapeCsvField(s.title) << ","
            << s.date << ","
            << s.status << ","
            << s.capacity << ","
            << s.registeredCount << ","
            << s.availableSeats << ","
            << s.attendedCount << ","
            << s.absentCount << ","
            << s.attendanceRate << "%,"
            << utils::formatCurrency(s.totalRevenuePaise) << ","
            << utils::formatCurrency(s.totalExpensePaise) << ","
            << utils::formatCurrency(s.netBalancePaise) << "\n";
    }
    return true;
}

} // namespace eventflow
