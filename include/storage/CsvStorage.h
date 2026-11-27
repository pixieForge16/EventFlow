#pragma once

#include "models/Event.h"
#include "models/Participant.h"
#include "models/Registration.h"
#include "models/Expense.h"
#include <string>
#include <vector>
#include <map>

namespace eventflow {

class CsvStorage {
private:
    std::string dataDir;

    std::string getEventsFilePath() const;
    std::string getParticipantsFilePath() const;
    std::string getRegistrationsFilePath() const;
    std::string getExpensesFilePath() const;

    bool atomicWrite(const std::string& targetPath, const std::string& content) const;
    void ensureDataDirectoryExists() const;

public:
    explicit CsvStorage(std::string dataDirectory = "data");

    bool loadEvents(std::vector<Event>& events) const;
    bool saveEvents(const std::vector<Event>& events) const;

    bool loadParticipants(std::vector<Participant>& participants) const;
    bool saveParticipants(const std::vector<Participant>& participants) const;

    bool loadRegistrations(std::vector<Registration>& registrations) const;
    bool saveRegistrations(const std::vector<Registration>& registrations) const;

    bool loadExpenses(std::vector<Expense>& expenses) const;
    bool saveExpenses(const std::vector<Expense>& expenses) const;

    bool initializeFilesIfMissing() const;
};

} // namespace eventflow
