#include "ui/Menu.h"
#include "ui/ConsoleUtils.h"
#include "utils/ValidationUtils.h"
#include <iomanip>
#include <iostream>

namespace eventflow {
namespace ui {

Menu::Menu(EventService& es, RegistrationService& rs, ExpenseService& exs, ReportService& reps)
    : eventService(es), regService(rs), expenseService(exs), reportService(reps) {}

void Menu::run() {
    while (true) {
        printHeader("EVENTFLOW - College Event Management & Registration");
        std::cout << "1. Manage Events\n"
                  << "2. Register Participant\n"
                  << "3. Manage Registrations\n"
                  << "4. Attendance\n"
                  << "5. Expense Management\n"
                  << "6. Reports\n"
                  << "7. Save and Exit\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 7);
        std::cout << "\n";

        switch (choice) {
            case 1:
                handleManageEvents();
                break;
            case 2:
                handleRegisterParticipant();
                break;
            case 3:
                handleManageRegistrations();
                break;
            case 4:
                handleAttendance();
                break;
            case 5:
                handleExpenseManagement();
                break;
            case 6:
                handleReports();
                break;
            case 7:
                eventService.save();
                regService.save();
                expenseService.save();
                printSuccess("All records persisted safely. Goodbye!");
                return;
        }
    }
}

// ---------------------- EVENT MANAGEMENT ----------------------

void Menu::handleManageEvents() {
    while (true) {
        printHeader("--- EVENT MANAGEMENT ---");
        std::cout << "1. Add Event\n"
                  << "2. View All Events\n"
                  << "3. Search Event by Title\n"
                  << "4. Update Event\n"
                  << "5. Cancel Event\n"
                  << "6. Back to Main Menu\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 6);
        std::cout << "\n";

        if (choice == 1) handleAddEvent();
        else if (choice == 2) handleViewAllEvents();
        else if (choice == 3) handleSearchEvent();
        else if (choice == 4) handleUpdateEvent();
        else if (choice == 5) handleCancelEvent();
        else if (choice == 6) break;
    }
}

void Menu::handleAddEvent() {
    printHeader("Add New Event");
    std::string title = readLine("Event title: ");
    std::string date = readLine("Date (YYYY-MM-DD): ");
    std::string venue = readLine("Venue: ");
    int capacity = readInt("Maximum capacity: ", 1, 100000);
    double fee = readDouble("Registration fee (INR): ", 0.0, 100000.0);

    std::string err;
    int id = eventService.createEvent(title, date, venue, capacity, utils::rupeesToPaise(fee), err);
    if (id > 0) {
        printSuccess("Event created successfully! Assigned Event ID: " + std::to_string(id));
    } else {
        printError(err);
    }
    pausePrompt();
}

void Menu::handleViewAllEvents() {
    printHeader("All Events");
    auto events = eventService.getAllEvents(true);
    if (events.empty()) {
        printInfo("No events recorded yet.");
    } else {
        eventService.sortEventsByDate(events, true);
        std::cout << std::left
                  << std::setw(8) << "ID"
                  << std::setw(22) << "Title"
                  << std::setw(12) << "Date"
                  << std::setw(18) << "Venue"
                  << std::setw(10) << "Capacity"
                  << std::setw(10) << "Fee (INR)"
                  << std::setw(10) << "Status"
                  << "\n";
        printDivider('-', 90);
        for (const auto& ev : events) {
            std::cout << std::left
                      << std::setw(8) << ev.getId()
                      << std::setw(22) << (ev.getTitle().length() > 20 ? ev.getTitle().substr(0, 17) + "..." : ev.getTitle())
                      << std::setw(12) << ev.getDate()
                      << std::setw(18) << (ev.getVenue().length() > 16 ? ev.getVenue().substr(0, 14) + "..." : ev.getVenue())
                      << std::setw(10) << ev.getCapacity()
                      << std::setw(10) << utils::formatCurrency(ev.getFeeInPaise())
                      << std::setw(10) << ev.getStatus()
                      << "\n";
        }
    }
    pausePrompt();
}

void Menu::handleSearchEvent() {
    printHeader("Search Event");
    std::string keyword = readLine("Enter title keyword to search: ");
    auto matches = eventService.searchEventsByTitle(keyword);
    if (matches.empty()) {
        printInfo("No events matched your search query.");
    } else {
        std::cout << "\nFound " << matches.size() << " matching event(s):\n";
        for (const auto& ev : matches) {
            std::cout << "ID: " << ev.getId()
                      << " | Title: " << ev.getTitle()
                      << " | Date: " << ev.getDate()
                      << " | Venue: " << ev.getVenue()
                      << " | Capacity: " << ev.getCapacity()
                      << " | Status: " << ev.getStatus() << "\n";
        }
    }
    pausePrompt();
}

void Menu::handleUpdateEvent() {
    printHeader("Update Event");
    int id = readInt("Enter Event ID to update: ", 1, 999999);
    const Event* ev = eventService.findEventById(id);
    if (!ev) {
        printError("Event not found with ID " + std::to_string(id));
        pausePrompt();
        return;
    }

    std::cout << "Updating Event: " << ev->getTitle() << " (Press Enter to keep current value)\n";
    std::string title = readLine("New title [" + ev->getTitle() + "]: ");
    if (utils::trim(title).empty()) title = ev->getTitle();

    std::string date = readLine("New date (YYYY-MM-DD) [" + ev->getDate() + "]: ");
    if (utils::trim(date).empty()) date = ev->getDate();

    std::string venue = readLine("New venue [" + ev->getVenue() + "]: ");
    if (utils::trim(venue).empty()) venue = ev->getVenue();

    std::cout << "Current capacity: " << ev->getCapacity() << "\n";
    int capacity = readInt("New capacity: ", 1, 100000);

    std::cout << "Current fee: " << utils::formatCurrency(ev->getFeeInPaise()) << "\n";
    double fee = readDouble("New fee (INR): ", 0.0, 100000.0);

    std::string err;
    if (eventService.updateEvent(id, title, date, venue, capacity, utils::rupeesToPaise(fee), err)) {
        printSuccess("Event updated successfully!");
    } else {
        printError(err);
    }
    pausePrompt();
}

void Menu::handleCancelEvent() {
    printHeader("Cancel Event");
    int id = readInt("Enter Event ID to cancel: ", 1, 999999);
    const Event* ev = eventService.findEventById(id);
    if (!ev) {
        printError("Event not found.");
        pausePrompt();
        return;
    }

    std::cout << "Event: " << ev->getTitle() << " (" << ev->getDate() << ")\n";
    int activeRegs = regService.getActiveRegistrationCount(id);
    if (activeRegs > 0) {
        std::cout << "[WARNING] This event currently has " << activeRegs << " active participant registration(s).\n";
    }

    if (readBool("Are you sure you want to cancel this event?")) {
        std::string err;
        if (eventService.cancelEvent(id, err)) {
            printSuccess("Event has been cancelled. Registrations are retained for historical audit.");
        } else {
            printError(err);
        }
    } else {
        printInfo("Cancellation aborted.");
    }
    pausePrompt();
}

// ---------------------- PARTICIPANT REGISTRATION ----------------------

void Menu::handleRegisterParticipant() {
    printHeader("Register Participant for Event");

    int eventId = readInt("Enter Event ID: ", 1, 999999);
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        printError("Event with ID " + std::to_string(eventId) + " does not exist.");
        pausePrompt();
        return;
    }
    if (!ev->isActive()) {
        printError("Cannot register. Event '" + ev->getTitle() + "' is cancelled.");
        pausePrompt();
        return;
    }

    int regCount = regService.getActiveRegistrationCount(eventId);
    if (regCount >= ev->getCapacity()) {
        printError("Event capacity is full! (" + std::to_string(regCount) + "/" +
                   std::to_string(ev->getCapacity()) + ")");
        pausePrompt();
        return;
    }

    std::cout << "Selected Event: " << ev->getTitle()
              << " | Available Seats: " << (ev->getCapacity() - regCount)
              << " | Fee: " << utils::formatCurrency(ev->getFeeInPaise()) << " INR\n\n";

    std::string name = readLine("Participant name: ");
    std::string email = readLine("Email: ");
    std::string phone = readLine("Phone: ");

    std::string err;
    int participantId = regService.getOrCreateParticipant(name, email, phone, err);
    if (participantId < 0) {
        printError(err);
        pausePrompt();
        return;
    }

    int regId = regService.registerParticipant(eventId, participantId, err);
    if (regId > 0) {
        printSuccess("Registration successful!");
        std::cout << "Participant ID: " << participantId << "\n";
        std::cout << "Registration ID: " << regId << "\n";
    } else {
        printError(err);
    }
    pausePrompt();
}

// ---------------------- MANAGE REGISTRATIONS ----------------------

void Menu::handleManageRegistrations() {
    while (true) {
        printHeader("--- MANAGE REGISTRATIONS ---");
        std::cout << "1. List Registrations by Event\n"
                  << "2. Search Registration by ID or Name\n"
                  << "3. Cancel Registration\n"
                  << "4. Back to Main Menu\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 4);
        std::cout << "\n";

        if (choice == 1) handleListRegistrationsByEvent();
        else if (choice == 2) handleSearchRegistration();
        else if (choice == 3) handleCancelRegistration();
        else if (choice == 4) break;
    }
}

void Menu::handleListRegistrationsByEvent() {
    int eventId = readInt("Enter Event ID: ", 1, 999999);
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        printError("Event not found.");
        pausePrompt();
        return;
    }

    printHeader("Registrations for Event: " + ev->getTitle());
    auto regs = regService.getRegistrationsForEvent(eventId);
    if (regs.empty()) {
        printInfo("No participants registered for this event.");
    } else {
        std::cout << std::left
                  << std::setw(10) << "Reg ID"
                  << std::setw(22) << "Participant Name"
                  << std::setw(25) << "Email"
                  << std::setw(14) << "Phone"
                  << std::setw(12) << "Attended"
                  << std::setw(12) << "Date"
                  << "\n";
        printDivider('-', 95);
        for (const auto& r : regs) {
            const Participant* p = regService.findParticipantById(r.getParticipantId());
            std::cout << std::left
                      << std::setw(10) << r.getId()
                      << std::setw(22) << (p ? p->getName() : "Unknown")
                      << std::setw(25) << (p ? p->getEmail() : "")
                      << std::setw(14) << (p ? p->getPhone() : "")
                      << std::setw(12) << (r.isAttended() ? "PRESENT" : "ABSENT")
                      << std::setw(12) << r.getRegisteredOn()
                      << "\n";
        }
    }
    pausePrompt();
}

void Menu::handleSearchRegistration() {
    printHeader("Search Registration");
    std::cout << "1. Search by Registration ID\n"
              << "2. Search by Participant Name\n";
    int opt = readInt("Choice: ", 1, 2);

    if (opt == 1) {
        int regId = readInt("Enter Registration ID: ", 1, 999999);
        const Registration* r = regService.findRegistrationById(regId);
        if (!r) {
            printError("Registration record not found.");
        } else {
            const Event* ev = eventService.findEventById(r->getEventId());
            const Participant* p = regService.findParticipantById(r->getParticipantId());
            std::cout << "\n--- Registration Details ---\n"
                      << "Registration ID : " << r->getId() << "\n"
                      << "Event           : " << (ev ? ev->getTitle() : "Unknown Event") << " (ID: " << r->getEventId() << ")\n"
                      << "Participant     : " << (p ? p->getName() : "Unknown") << " (ID: " << r->getParticipantId() << ")\n"
                      << "Email           : " << (p ? p->getEmail() : "") << "\n"
                      << "Phone           : " << (p ? p->getPhone() : "") << "\n"
                      << "Attendance      : " << (r->isAttended() ? "PRESENT" : "ABSENT") << "\n"
                      << "Registered On   : " << r->getRegisteredOn() << "\n";
        }
    } else {
        std::string name = readLine("Enter participant name to search: ");
        auto matches = regService.searchParticipantsByName(name);
        if (matches.empty()) {
            printInfo("No participants matched.");
        } else {
            for (const auto& p : matches) {
                std::cout << "\nParticipant: " << p.getName() << " (ID: " << p.getId() << ", " << p.getEmail() << ")\n";
                auto userRegs = regService.getRegistrationsForParticipant(p.getId());
                for (const auto& r : userRegs) {
                    const Event* ev = eventService.findEventById(r.getEventId());
                    std::cout << "  -> Reg ID: " << r.getId()
                              << " | Event: " << (ev ? ev->getTitle() : "Unknown")
                              << " | Attended: " << (r.isAttended() ? "YES" : "NO") << "\n";
                }
            }
        }
    }
    pausePrompt();
}

void Menu::handleCancelRegistration() {
    printHeader("Cancel Registration");
    int regId = readInt("Enter Registration ID to cancel: ", 1, 999999);
    const Registration* r = regService.findRegistrationById(regId);
    if (!r) {
        printError("Registration not found.");
        pausePrompt();
        return;
    }

    if (readBool("Are you sure you want to cancel this registration?")) {
        std::string err;
        if (regService.cancelRegistration(regId, err)) {
            printSuccess("Registration ID " + std::to_string(regId) + " successfully cancelled.");
        } else {
            printError(err);
        }
    }
    pausePrompt();
}

// ---------------------- ATTENDANCE ----------------------

void Menu::handleAttendance() {
    while (true) {
        printHeader("--- ATTENDANCE ---");
        std::cout << "1. Mark Attendance by Registration ID\n"
                  << "2. View Attendance Summary for Event\n"
                  << "3. Back to Main Menu\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 3);
        std::cout << "\n";

        if (choice == 1) handleMarkAttendance();
        else if (choice == 2) handleViewAttendanceSummary();
        else if (choice == 3) break;
    }
}

void Menu::handleMarkAttendance() {
    printHeader("Mark Attendance");
    int regId = readInt("Enter Registration ID: ", 1, 999999);
    const Registration* r = regService.findRegistrationById(regId);
    if (!r) {
        printError("Registration not found with ID " + std::to_string(regId));
        pausePrompt();
        return;
    }

    const Event* ev = eventService.findEventById(r->getEventId());
    const Participant* p = regService.findParticipantById(r->getParticipantId());
    std::cout << "Participant: " << (p ? p->getName() : "Unknown")
              << " | Event: " << (ev ? ev->getTitle() : "Unknown")
              << " | Current Status: " << (r->isAttended() ? "PRESENT" : "ABSENT") << "\n";

    bool markAs = readBool("Mark as PRESENT? (select 'n' for ABSENT)");
    std::string err;
    if (regService.markAttendance(regId, markAs, err)) {
        printSuccess("Attendance marked as " + std::string(markAs ? "PRESENT." : "ABSENT."));
    } else {
        printError(err);
    }
    pausePrompt();
}

void Menu::handleViewAttendanceSummary() {
    int eventId = readInt("Enter Event ID: ", 1, 999999);
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        printError("Event not found.");
        pausePrompt();
        return;
    }

    auto summary = reportService.generateEventSummary(eventId);
    printHeader("Attendance Summary - " + summary.title);
    std::cout << "Date            : " << summary.date << "\n"
              << "Total Registered: " << summary.registeredCount << "\n"
              << "Present         : " << summary.attendedCount << "\n"
              << "Absent          : " << summary.absentCount << "\n"
              << "Attendance Rate : " << std::fixed << std::setprecision(2) << summary.attendanceRate << "%\n";
    pausePrompt();
}

// ---------------------- EXPENSES ----------------------

void Menu::handleExpenseManagement() {
    while (true) {
        printHeader("--- EXPENSE MANAGEMENT ---");
        std::cout << "1. Add Expense\n"
                  << "2. View Expenses by Event\n"
                  << "3. Overall Expense Summary\n"
                  << "4. Back to Main Menu\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 4);
        std::cout << "\n";

        if (choice == 1) handleAddExpense();
        else if (choice == 2) handleViewExpensesByEvent();
        else if (choice == 3) handleOverallExpenseSummary();
        else if (choice == 4) break;
    }
}

void Menu::handleAddExpense() {
    printHeader("Add Event Expense");
    int eventId = readInt("Enter Event ID: ", 1, 999999);
    if (!eventService.exists(eventId)) {
        printError("Event does not exist.");
        pausePrompt();
        return;
    }

    std::string cat = readLine("Category (e.g. Venue, Catering, Logistics, Prizes): ");
    std::string desc = readLine("Description: ");
    double amount = readDouble("Amount (INR): ", 0.0, 10000000.0);
    std::string date = readLine("Date (YYYY-MM-DD) [Leave blank for today]: ");
    if (utils::trim(date).empty()) date = utils::getCurrentDate();

    std::string err;
    int expId = expenseService.addExpense(eventId, cat, desc, utils::rupeesToPaise(amount), date, err);
    if (expId > 0) {
        printSuccess("Expense recorded successfully! ID: " + std::to_string(expId));
    } else {
        printError(err);
    }
    pausePrompt();
}

void Menu::handleViewExpensesByEvent() {
    int eventId = readInt("Enter Event ID: ", 1, 999999);
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        printError("Event not found.");
        pausePrompt();
        return;
    }

    printHeader("Expenses for Event: " + ev->getTitle());
    auto list = expenseService.getExpensesForEvent(eventId);
    if (list.empty()) {
        printInfo("No expenses logged for this event.");
    } else {
        expenseService.sortExpensesByAmount(list, false);
        std::cout << std::left
                  << std::setw(10) << "Exp ID"
                  << std::setw(18) << "Category"
                  << std::setw(28) << "Description"
                  << std::setw(15) << "Amount (INR)"
                  << std::setw(12) << "Date"
                  << "\n";
        printDivider('-', 85);
        for (const auto& e : list) {
            std::cout << std::left
                      << std::setw(10) << e.getId()
                      << std::setw(18) << e.getCategory()
                      << std::setw(28) << (e.getDescription().length() > 25 ? e.getDescription().substr(0, 22) + "..." : e.getDescription())
                      << std::setw(15) << utils::formatCurrency(e.getAmountInPaise())
                      << std::setw(12) << e.getExpenseDate()
                      << "\n";
        }
        printDivider('-', 85);
        long long total = expenseService.getTotalExpensesForEvent(eventId);
        std::cout << "Total Expenses: INR " << utils::formatCurrency(total) << "\n";
    }
    pausePrompt();
}

void Menu::handleOverallExpenseSummary() {
    printHeader("Overall Expense Summary Across All Events");
    long long grandTotal = expenseService.getOverallTotalExpenses();
    auto allExpenses = expenseService.getAllExpenses();
    std::cout << "Total logged expenses: " << allExpenses.size() << "\n";
    std::cout << "Grand Total Amount: INR " << utils::formatCurrency(grandTotal) << "\n";
    pausePrompt();
}

// ---------------------- REPORTS ----------------------

void Menu::handleReports() {
    while (true) {
        printHeader("--- REPORTS & ANALYTICS ---");
        std::cout << "1. Detailed Event Summary Report\n"
                  << "2. All Events Financial & Attendance Table\n"
                  << "3. Export Report to CSV\n"
                  << "4. Back to Main Menu\n";
        printDivider('-', 60);

        int choice = readInt("Choose an option: ", 1, 4);
        std::cout << "\n";

        if (choice == 1) handleEventDetailedReport();
        else if (choice == 2) handleAllEventsReport();
        else if (choice == 3) handleExportReportCsv();
        else if (choice == 4) break;
    }
}

void Menu::handleEventDetailedReport() {
    int eventId = readInt("Enter Event ID: ", 1, 999999);
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        printError("Event not found.");
        pausePrompt();
        return;
    }

    auto summary = reportService.generateEventSummary(eventId);
    printHeader("REPORT: " + summary.title);
    std::cout << "Event ID           : " << summary.eventId << "\n"
              << "Date & Status      : " << summary.date << " [" << summary.status << "]\n"
              << "Venue              : " << ev->getVenue() << "\n"
              << "Capacity           : " << summary.capacity << "\n"
              << "Registrations      : " << summary.registeredCount << "\n"
              << "Seats Available    : " << summary.availableSeats << "\n"
              << "Present            : " << summary.attendedCount << "\n"
              << "Absent             : " << summary.absentCount << "\n"
              << "Attendance Rate    : " << std::fixed << std::setprecision(2) << summary.attendanceRate << "%\n"
              << "Total Revenue      : INR " << utils::formatCurrency(summary.totalRevenuePaise) << "\n"
              << "Total Expenses     : INR " << utils::formatCurrency(summary.totalExpensePaise) << "\n"
              << "Net Balance        : INR " << utils::formatCurrency(summary.netBalancePaise)
              << (summary.netBalancePaise >= 0 ? " (SURPLUS)\n" : " (DEFICIT)\n");
    pausePrompt();
}

void Menu::handleAllEventsReport() {
    printHeader("Comprehensive Event Summary");
    auto summaries = reportService.generateAllSummaries();
    if (summaries.empty()) {
        printInfo("No events available to report.");
    } else {
        std::cout << std::left
                  << std::setw(6) << "ID"
                  << std::setw(20) << "Title"
                  << std::setw(8) << "Cap"
                  << std::setw(8) << "Reg"
                  << std::setw(8) << "Att"
                  << std::setw(8) << "Att%"
                  << std::setw(12) << "Rev (INR)"
                  << std::setw(12) << "Exp (INR)"
                  << std::setw(12) << "Net (INR)"
                  << "\n";
        printDivider('-', 96);
        for (const auto& s : summaries) {
            std::cout << std::left
                      << std::setw(6) << s.eventId
                      << std::setw(20) << (s.title.length() > 18 ? s.title.substr(0, 15) + "..." : s.title)
                      << std::setw(8) << s.capacity
                      << std::setw(8) << s.registeredCount
                      << std::setw(8) << s.attendedCount
                      << std::setw(7) << std::fixed << std::setprecision(1) << s.attendanceRate << "%"
                      << std::setw(12) << utils::formatCurrency(s.totalRevenuePaise)
                      << std::setw(12) << utils::formatCurrency(s.totalExpensePaise)
                      << std::setw(12) << utils::formatCurrency(s.netBalancePaise)
                      << "\n";
        }
    }
    pausePrompt();
}

void Menu::handleExportReportCsv() {
    printHeader("Export Reports to CSV");
    std::cout << "1. Export Single Event Report\n"
              << "2. Export Overall Events Summary Report\n";
    int opt = readInt("Option: ", 1, 2);

    std::string path = readLine("Enter output CSV file path: ");
    if (utils::trim(path).empty()) {
        printError("Invalid file path.");
        pausePrompt();
        return;
    }

    std::string err;
    bool success = false;
    if (opt == 1) {
        int eventId = readInt("Enter Event ID: ", 1, 999999);
        success = reportService.exportEventReportCsv(eventId, path, err);
    } else {
        success = reportService.exportOverallReportCsv(path, err);
    }

    if (success) {
        printSuccess("Report exported successfully to: " + path);
    } else {
        printError("Export failed: " + err);
    }
    pausePrompt();
}

} // namespace ui
} // namespace eventflow
