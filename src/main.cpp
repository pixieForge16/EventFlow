#include "storage/CsvStorage.h"
#include "services/EventService.h"
#include "services/RegistrationService.h"
#include "services/ExpenseService.h"
#include "services/ReportService.h"
#include "ui/Menu.h"
#include <iostream>

int main() {
    try {
        std::string dataDir = "data";
        eventflow::CsvStorage storage(dataDir);
        storage.initializeFilesIfMissing();

        eventflow::EventService eventService(storage);
        eventService.load();

        eventflow::RegistrationService regService(eventService, storage);
        regService.load();

        eventflow::ExpenseService expenseService(eventService, storage);
        expenseService.load();

        eventflow::ReportService reportService(eventService, regService, expenseService);

        eventflow::ui::Menu menu(eventService, regService, expenseService, reportService);
        menu.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal Exception: " << ex.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal exception occurred." << std::endl;
        return 1;
    }

    return 0;
}
