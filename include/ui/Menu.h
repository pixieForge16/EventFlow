#pragma once

#include "services/EventService.h"
#include "services/RegistrationService.h"
#include "services/ExpenseService.h"
#include "services/ReportService.h"

namespace eventflow {
namespace ui {

class Menu {
private:
    EventService& eventService;
    RegistrationService& regService;
    ExpenseService& expenseService;
    ReportService& reportService;

    void handleManageEvents();
    void handleAddEvent();
    void handleViewAllEvents();
    void handleSearchEvent();
    void handleUpdateEvent();
    void handleCancelEvent();

    void handleRegisterParticipant();

    void handleManageRegistrations();
    void handleListRegistrationsByEvent();
    void handleSearchRegistration();
    void handleCancelRegistration();

    void handleAttendance();
    void handleMarkAttendance();
    void handleViewAttendanceSummary();

    void handleExpenseManagement();
    void handleAddExpense();
    void handleViewExpensesByEvent();
    void handleOverallExpenseSummary();

    void handleReports();
    void handleEventDetailedReport();
    void handleAllEventsReport();
    void handleExportReportCsv();

public:
    Menu(EventService& es, RegistrationService& rs, ExpenseService& exs, ReportService& reps);
    void run();
};

} // namespace ui
} // namespace eventflow
