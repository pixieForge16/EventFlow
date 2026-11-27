#include "services/RegistrationService.h"
#include "utils/ValidationUtils.h"
#include <algorithm>

namespace eventflow {

RegistrationService::RegistrationService(EventService& eventService, CsvStorage& storage)
    : eventService(eventService), storage(storage),
      nextParticipantId(2001), nextRegistrationId(5001) {}

void RegistrationService::updateNextIds() {
    int maxPId = 2000;
    for (const auto& p : participants) {
        if (p.getId() > maxPId) maxPId = p.getId();
    }
    nextParticipantId = maxPId + 1;

    int maxRId = 5000;
    for (const auto& r : registrations) {
        if (r.getId() > maxRId) maxRId = r.getId();
    }
    nextRegistrationId = maxRId + 1;
}

bool RegistrationService::load() {
    bool okP = storage.loadParticipants(participants);
    bool okR = storage.loadRegistrations(registrations);
    updateNextIds();
    return okP && okR;
}

bool RegistrationService::save() {
    bool okP = storage.saveParticipants(participants);
    bool okR = storage.saveRegistrations(registrations);
    return okP && okR;
}

int RegistrationService::getOrCreateParticipant(const std::string& name, const std::string& email,
                                                const std::string& phone, std::string& errorMessage) {
    std::string trimmedName = utils::trim(name);
    std::string trimmedEmail = utils::toLower(utils::trim(email));
    std::string trimmedPhone = utils::trim(phone);

    if (trimmedName.empty()) {
        errorMessage = "Participant name cannot be empty.";
        return -1;
    }
    if (!utils::isValidEmail(trimmedEmail)) {
        errorMessage = "Invalid email format.";
        return -1;
    }
    if (!utils::isValidPhone(trimmedPhone)) {
        errorMessage = "Invalid phone number (must be 10-12 digits).";
        return -1;
    }

    // Check if participant already exists by email
    for (const auto& p : participants) {
        if (utils::toLower(p.getEmail()) == trimmedEmail) {
            return p.getId();
        }
    }

    int id = nextParticipantId++;
    Participant p(id, trimmedName, trimmedEmail, trimmedPhone);
    participants.push_back(p);
    save();
    return id;
}

const Participant* RegistrationService::findParticipantById(int participantId) const {
    for (const auto& p : participants) {
        if (p.getId() == participantId) return &p;
    }
    return nullptr;
}

const Participant* RegistrationService::findParticipantByEmail(const std::string& email) const {
    std::string target = utils::toLower(utils::trim(email));
    for (const auto& p : participants) {
        if (utils::toLower(p.getEmail()) == target) return &p;
    }
    return nullptr;
}

std::vector<Participant> RegistrationService::searchParticipantsByName(const std::string& name) const {
    std::string target = utils::toLower(utils::trim(name));
    std::vector<Participant> matches;
    for (const auto& p : participants) {
        if (utils::toLower(p.getName()).find(target) != std::string::npos) {
            matches.push_back(p);
        }
    }
    return matches;
}

std::vector<Participant> RegistrationService::getAllParticipants() const {
    return participants;
}

bool RegistrationService::updateParticipant(int id, const std::string& name, const std::string& email,
                                           const std::string& phone, std::string& errorMessage) {
    for (auto& p : participants) {
        if (p.getId() == id) {
            std::string tName = utils::trim(name);
            std::string tEmail = utils::toLower(utils::trim(email));
            std::string tPhone = utils::trim(phone);

            if (tName.empty()) {
                errorMessage = "Name cannot be empty.";
                return false;
            }
            if (!utils::isValidEmail(tEmail)) {
                errorMessage = "Invalid email.";
                return false;
            }
            if (!utils::isValidPhone(tPhone)) {
                errorMessage = "Invalid phone.";
                return false;
            }

            p.setName(tName);
            p.setEmail(tEmail);
            p.setPhone(tPhone);
            save();
            return true;
        }
    }
    errorMessage = "Participant not found.";
    return false;
}

int RegistrationService::registerParticipant(int eventId, int participantId, std::string& errorMessage) {
    const Event* ev = eventService.findEventById(eventId);
    if (!ev) {
        errorMessage = "Error: Event with ID " + std::to_string(eventId) + " does not exist.";
        return -1;
    }
    if (!ev->isActive()) {
        errorMessage = "Error: Cannot register. Event is cancelled.";
        return -1;
    }

    const Participant* part = findParticipantById(participantId);
    if (!part) {
        errorMessage = "Error: Participant with ID " + std::to_string(participantId) + " does not exist.";
        return -1;
    }

    if (isParticipantRegistered(eventId, participantId)) {
        errorMessage = "Error: Participant '" + part->getName() + "' is already registered for this event.";
        return -1;
    }

    int currentCount = getActiveRegistrationCount(eventId);
    if (currentCount >= ev->getCapacity()) {
        errorMessage = "Error: Event capacity full (" + std::to_string(currentCount) + "/" +
                       std::to_string(ev->getCapacity()) + "). Cannot register.";
        return -1;
    }

    int regId = nextRegistrationId++;
    Registration reg(regId, eventId, participantId, false, utils::getCurrentDate());
    registrations.push_back(reg);

    if (!save()) {
        errorMessage = "Registration succeeded in memory but failed to save to disk.";
        return regId;
    }

    errorMessage.clear();
    return regId;
}

bool RegistrationService::cancelRegistration(int registrationId, std::string& errorMessage) {
    auto it = std::find_if(registrations.begin(), registrations.end(),
                           [registrationId](const Registration& r) { return r.getId() == registrationId; });
    if (it == registrations.end()) {
        errorMessage = "Registration ID " + std::to_string(registrationId) + " not found.";
        return false;
    }

    registrations.erase(it);
    save();
    return true;
}

bool RegistrationService::markAttendance(int registrationId, bool attended, std::string& errorMessage) {
    for (auto& r : registrations) {
        if (r.getId() == registrationId) {
            r.setAttended(attended);
            save();
            return true;
        }
    }
    errorMessage = "Registration ID " + std::to_string(registrationId) + " not found.";
    return false;
}

const Registration* RegistrationService::findRegistrationById(int registrationId) const {
    for (const auto& r : registrations) {
        if (r.getId() == registrationId) return &r;
    }
    return nullptr;
}

std::vector<Registration> RegistrationService::getRegistrationsForEvent(int eventId) const {
    std::vector<Registration> result;
    for (const auto& r : registrations) {
        if (r.getEventId() == eventId) {
            result.push_back(r);
        }
    }
    return result;
}

std::vector<Registration> RegistrationService::getRegistrationsForParticipant(int participantId) const {
    std::vector<Registration> result;
    for (const auto& r : registrations) {
        if (r.getParticipantId() == participantId) {
            result.push_back(r);
        }
    }
    return result;
}

std::vector<Registration> RegistrationService::getAllRegistrations() const {
    return registrations;
}

int RegistrationService::getActiveRegistrationCount(int eventId) const {
    int count = 0;
    for (const auto& r : registrations) {
        if (r.getEventId() == eventId) count++;
    }
    return count;
}

int RegistrationService::getAttendedCount(int eventId) const {
    int count = 0;
    for (const auto& r : registrations) {
        if (r.getEventId() == eventId && r.isAttended()) count++;
    }
    return count;
}

bool RegistrationService::isParticipantRegistered(int eventId, int participantId) const {
    for (const auto& r : registrations) {
        if (r.getEventId() == eventId && r.getParticipantId() == participantId) {
            return true;
        }
    }
    return false;
}

bool RegistrationService::hasRegistrationsForEvent(int eventId) const {
    return getActiveRegistrationCount(eventId) > 0;
}

} // namespace eventflow
