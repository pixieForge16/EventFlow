#include "storage/CsvStorage.h"
#include "utils/ValidationUtils.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

namespace eventflow {

CsvStorage::CsvStorage(std::string dataDirectory)
    : dataDir(std::move(dataDirectory)) {
    ensureDataDirectoryExists();
}

void CsvStorage::ensureDataDirectoryExists() const {
    std::error_code ec;
    if (!fs::exists(dataDir, ec)) {
        fs::create_directories(dataDir, ec);
    }
}

std::string CsvStorage::getEventsFilePath() const {
    return (fs::path(dataDir) / "events.csv").string();
}

std::string CsvStorage::getParticipantsFilePath() const {
    return (fs::path(dataDir) / "participants.csv").string();
}

std::string CsvStorage::getRegistrationsFilePath() const {
    return (fs::path(dataDir) / "registrations.csv").string();
}

std::string CsvStorage::getExpensesFilePath() const {
    return (fs::path(dataDir) / "expenses.csv").string();
}

bool CsvStorage::atomicWrite(const std::string& targetPath, const std::string& content) const {
    ensureDataDirectoryExists();
    std::string tempPath = targetPath + ".tmp";

    {
        std::ofstream outFile(tempPath, std::ios::out | std::ios::trunc);
        if (!outFile.is_open()) {
            return false;
        }
        outFile << content;
        outFile.flush();
        if (!outFile.good()) {
            return false;
        }
    }

    std::error_code ec;
    // If target exists, remove it before rename for Windows atomic replace compatibility
    if (fs::exists(targetPath, ec)) {
        fs::remove(targetPath, ec);
    }
    fs::rename(tempPath, targetPath, ec);
    if (ec) {
        // Fallback: try copy and remove
        fs::copy_file(tempPath, targetPath, fs::copy_options::overwrite_existing, ec);
        fs::remove(tempPath, ec);
    }
    return !ec;
}

bool CsvStorage::initializeFilesIfMissing() const {
    ensureDataDirectoryExists();

    std::error_code ec;
    // events.csv
    std::string eventsPath = getEventsFilePath();
    if (!fs::exists(eventsPath, ec)) {
        std::string header = "id,title,date,venue,capacity,registration_fee,status\n";
        atomicWrite(eventsPath, header);
    }

    // participants.csv
    std::string partsPath = getParticipantsFilePath();
    if (!fs::exists(partsPath, ec)) {
        std::string header = "id,name,email,phone\n";
        atomicWrite(partsPath, header);
    }

    // registrations.csv
    std::string regsPath = getRegistrationsFilePath();
    if (!fs::exists(regsPath, ec)) {
        std::string header = "id,event_id,participant_id,attended,registered_on\n";
        atomicWrite(regsPath, header);
    }

    // expenses.csv
    std::string expsPath = getExpensesFilePath();
    if (!fs::exists(expsPath, ec)) {
        std::string header = "id,event_id,category,description,amount,expense_date\n";
        atomicWrite(expsPath, header);
    }

    return true;
}

bool CsvStorage::loadEvents(std::vector<Event>& events) const {
    events.clear();
    std::string filePath = getEventsFilePath();
    std::ifstream inFile(filePath);
    if (!inFile.is_open()) {
        return false;
    }

    std::string line;
    bool isHeader = true;
    while (std::getline(inFile, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        auto fields = utils::parseCsvLine(line);
        if (fields.size() < 7) continue;

        try {
            int id = std::stoi(fields[0]);
            std::string title = fields[1];
            std::string date = fields[2];
            std::string venue = fields[3];
            int capacity = std::stoi(fields[4]);
            double feeRupees = std::stod(fields[5]);
            long long feePaise = utils::rupeesToPaise(feeRupees);
            std::string status = fields[6];

            Event ev(id, title, date, venue, capacity, feePaise, status);
            events.push_back(ev);
        } catch (...) {
            // skip malformed row
        }
    }
    return true;
}

bool CsvStorage::saveEvents(const std::vector<Event>& events) const {
    std::ostringstream oss;
    oss << "id,title,date,venue,capacity,registration_fee,status\n";
    for (const auto& ev : events) {
        oss << ev.getId() << ","
            << utils::escapeCsvField(ev.getTitle()) << ","
            << utils::escapeCsvField(ev.getDate()) << ","
            << utils::escapeCsvField(ev.getVenue()) << ","
            << ev.getCapacity() << ","
            << utils::formatCurrency(ev.getFeeInPaise()) << ","
            << utils::escapeCsvField(ev.getStatus()) << "\n";
    }
    return atomicWrite(getEventsFilePath(), oss.str());
}

bool CsvStorage::loadParticipants(std::vector<Participant>& participants) const {
    participants.clear();
    std::string filePath = getParticipantsFilePath();
    std::ifstream inFile(filePath);
    if (!inFile.is_open()) {
        return false;
    }

    std::string line;
    bool isHeader = true;
    while (std::getline(inFile, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        auto fields = utils::parseCsvLine(line);
        if (fields.size() < 4) continue;

        try {
            int id = std::stoi(fields[0]);
            std::string name = fields[1];
            std::string email = fields[2];
            std::string phone = fields[3];

            Participant p(id, name, email, phone);
            participants.push_back(p);
        } catch (...) {
            // skip malformed row
        }
    }
    return true;
}

bool CsvStorage::saveParticipants(const std::vector<Participant>& participants) const {
    std::ostringstream oss;
    oss << "id,name,email,phone\n";
    for (const auto& p : participants) {
        oss << p.getId() << ","
            << utils::escapeCsvField(p.getName()) << ","
            << utils::escapeCsvField(p.getEmail()) << ","
            << utils::escapeCsvField(p.getPhone()) << "\n";
    }
    return atomicWrite(getParticipantsFilePath(), oss.str());
}

bool CsvStorage::loadRegistrations(std::vector<Registration>& registrations) const {
    registrations.clear();
    std::string filePath = getRegistrationsFilePath();
    std::ifstream inFile(filePath);
    if (!inFile.is_open()) {
        return false;
    }

    std::string line;
    bool isHeader = true;
    while (std::getline(inFile, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        auto fields = utils::parseCsvLine(line);
        if (fields.size() < 5) continue;

        try {
            int id = std::stoi(fields[0]);
            int eventId = std::stoi(fields[1]);
            int participantId = std::stoi(fields[2]);
            bool attended = (fields[3] == "1" || utils::toLower(fields[3]) == "true" || utils::toLower(fields[3]) == "yes");
            std::string registeredOn = fields[4];

            Registration r(id, eventId, participantId, attended, registeredOn);
            registrations.push_back(r);
        } catch (...) {
            // skip malformed row
        }
    }
    return true;
}

bool CsvStorage::saveRegistrations(const std::vector<Registration>& registrations) const {
    std::ostringstream oss;
    oss << "id,event_id,participant_id,attended,registered_on\n";
    for (const auto& r : registrations) {
        oss << r.getId() << ","
            << r.getEventId() << ","
            << r.getParticipantId() << ","
            << (r.isAttended() ? 1 : 0) << ","
            << utils::escapeCsvField(r.getRegisteredOn()) << "\n";
    }
    return atomicWrite(getRegistrationsFilePath(), oss.str());
}

bool CsvStorage::loadExpenses(std::vector<Expense>& expenses) const {
    expenses.clear();
    std::string filePath = getExpensesFilePath();
    std::ifstream inFile(filePath);
    if (!inFile.is_open()) {
        return false;
    }

    std::string line;
    bool isHeader = true;
    while (std::getline(inFile, line)) {
        if (line.empty()) continue;
        if (isHeader) {
            isHeader = false;
            continue;
        }
        auto fields = utils::parseCsvLine(line);
        if (fields.size() < 6) continue;

        try {
            int id = std::stoi(fields[0]);
            int eventId = std::stoi(fields[1]);
            std::string category = fields[2];
            std::string description = fields[3];
            double amountRupees = std::stod(fields[4]);
            long long amountPaise = utils::rupeesToPaise(amountRupees);
            std::string expenseDate = fields[5];

            Expense exp(id, eventId, category, description, amountPaise, expenseDate);
            expenses.push_back(exp);
        } catch (...) {
            // skip malformed row
        }
    }
    return true;
}

bool CsvStorage::saveExpenses(const std::vector<Expense>& expenses) const {
    std::ostringstream oss;
    oss << "id,event_id,category,description,amount,expense_date\n";
    for (const auto& exp : expenses) {
        oss << exp.getId() << ","
            << exp.getEventId() << ","
            << utils::escapeCsvField(exp.getCategory()) << ","
            << utils::escapeCsvField(exp.getDescription()) << ","
            << utils::formatCurrency(exp.getAmountInPaise()) << ","
            << utils::escapeCsvField(exp.getExpenseDate()) << "\n";
    }
    return atomicWrite(getExpensesFilePath(), oss.str());
}

} // namespace eventflow
