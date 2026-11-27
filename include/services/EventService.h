#pragma once

#include "models/Event.h"
#include "storage/CsvStorage.h"
#include <vector>
#include <optional>
#include <string>

namespace eventflow {

class EventService {
private:
    std::vector<Event> events;
    CsvStorage& storage;
    int nextId;

    void updateNextId();

public:
    explicit EventService(CsvStorage& storage);

    bool load();
    bool save();

    int createEvent(const std::string& title, const std::string& date,
                    const std::string& venue, int capacity, long long feeInPaise,
                    std::string& errorMessage);

    bool updateEvent(int eventId, const std::string& title, const std::string& date,
                     const std::string& venue, int capacity, long long feeInPaise,
                     std::string& errorMessage);

    bool cancelEvent(int eventId, std::string& errorMessage);

    const Event* findEventById(int eventId) const;
    std::vector<Event> searchEventsByTitle(const std::string& keyword) const;
    std::vector<Event> getAllEvents(bool includeCancelled = true) const;
    void sortEventsByDate(std::vector<Event>& list, bool ascending = true) const;

    bool exists(int eventId) const;
};

} // namespace eventflow
