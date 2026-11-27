#include "services/EventService.h"
#include "utils/ValidationUtils.h"
#include <algorithm>

namespace eventflow {

EventService::EventService(CsvStorage& storage)
    : storage(storage), nextId(1001) {}

void EventService::updateNextId() {
    int maxId = 1000;
    for (const auto& ev : events) {
        if (ev.getId() > maxId) {
            maxId = ev.getId();
        }
    }
    nextId = maxId + 1;
}

bool EventService::load() {
    bool ok = storage.loadEvents(events);
    updateNextId();
    return ok;
}

bool EventService::save() {
    return storage.saveEvents(events);
}

int EventService::createEvent(const std::string& title, const std::string& date,
                              const std::string& venue, int capacity, long long feeInPaise,
                              std::string& errorMessage) {
    std::string trimmedTitle = utils::trim(title);
    if (trimmedTitle.empty()) {
        errorMessage = "Event title cannot be empty.";
        return -1;
    }
    if (!utils::isValidDate(date)) {
        errorMessage = "Invalid date format. Expected YYYY-MM-DD.";
        return -1;
    }
    std::string trimmedVenue = utils::trim(venue);
    if (trimmedVenue.empty()) {
        errorMessage = "Venue cannot be empty.";
        return -1;
    }
    if (capacity <= 0) {
        errorMessage = "Event capacity must be greater than zero.";
        return -1;
    }
    if (feeInPaise < 0) {
        errorMessage = "Registration fee cannot be negative.";
        return -1;
    }

    int id = nextId++;
    Event newEvent(id, trimmedTitle, date, trimmedVenue, capacity, feeInPaise, "Active");
    events.push_back(newEvent);

    if (!save()) {
        errorMessage = "Event created in memory, but failed to persist to disk.";
        return id;
    }

    errorMessage.clear();
    return id;
}

bool EventService::updateEvent(int eventId, const std::string& title, const std::string& date,
                               const std::string& venue, int capacity, long long feeInPaise,
                               std::string& errorMessage) {
    for (auto& ev : events) {
        if (ev.getId() == eventId) {
            std::string trimmedTitle = utils::trim(title);
            if (trimmedTitle.empty()) {
                errorMessage = "Event title cannot be empty.";
                return false;
            }
            if (!utils::isValidDate(date)) {
                errorMessage = "Invalid date format. Expected YYYY-MM-DD.";
                return false;
            }
            std::string trimmedVenue = utils::trim(venue);
            if (trimmedVenue.empty()) {
                errorMessage = "Venue cannot be empty.";
                return false;
            }
            if (capacity <= 0) {
                errorMessage = "Capacity must be greater than zero.";
                return false;
            }
            if (feeInPaise < 0) {
                errorMessage = "Registration fee cannot be negative.";
                return false;
            }

            ev.setTitle(trimmedTitle);
            ev.setDate(date);
            ev.setVenue(trimmedVenue);
            ev.setCapacity(capacity);
            ev.setFeeInPaise(feeInPaise);

            if (!save()) {
                errorMessage = "Event updated, but failed to write to disk.";
                return false;
            }
            errorMessage.clear();
            return true;
        }
    }
    errorMessage = "Event with ID " + std::to_string(eventId) + " not found.";
    return false;
}

bool EventService::cancelEvent(int eventId, std::string& errorMessage) {
    for (auto& ev : events) {
        if (ev.getId() == eventId) {
            if (ev.getStatus() == "Cancelled") {
                errorMessage = "Event is already cancelled.";
                return false;
            }
            ev.setStatus("Cancelled");
            if (!save()) {
                errorMessage = "Event cancelled in memory, but failed to write to disk.";
                return false;
            }
            errorMessage.clear();
            return true;
        }
    }
    errorMessage = "Event with ID " + std::to_string(eventId) + " not found.";
    return false;
}

const Event* EventService::findEventById(int eventId) const {
    for (const auto& ev : events) {
        if (ev.getId() == eventId) {
            return &ev;
        }
    }
    return nullptr;
}

std::vector<Event> EventService::searchEventsByTitle(const std::string& keyword) const {
    std::string lowerKeyword = utils::toLower(utils::trim(keyword));
    std::vector<Event> matches;
    for (const auto& ev : events) {
        if (utils::toLower(ev.getTitle()).find(lowerKeyword) != std::string::npos) {
            matches.push_back(ev);
        }
    }
    return matches;
}

std::vector<Event> EventService::getAllEvents(bool includeCancelled) const {
    if (includeCancelled) return events;
    std::vector<Event> active;
    for (const auto& ev : events) {
        if (ev.isActive()) {
            active.push_back(ev);
        }
    }
    return active;
}

void EventService::sortEventsByDate(std::vector<Event>& list, bool ascending) const {
    std::sort(list.begin(), list.end(), [ascending](const Event& a, const Event& b) {
        return ascending ? (a.getDate() < b.getDate()) : (a.getDate() > b.getDate());
    });
}

bool EventService::exists(int eventId) const {
    return findEventById(eventId) != nullptr;
}

} // namespace eventflow
