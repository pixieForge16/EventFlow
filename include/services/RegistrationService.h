#pragma once

#include "models/Participant.h"
#include "models/Registration.h"
#include "services/EventService.h"
#include "storage/CsvStorage.h"
#include <vector>
#include <string>

namespace eventflow {

class RegistrationService {
private:
    std::vector<Participant> participants;
    std::vector<Registration> registrations;
    EventService& eventService;
    CsvStorage& storage;
    int nextParticipantId;
    int nextRegistrationId;

    void updateNextIds();

public:
    RegistrationService(EventService& eventService, CsvStorage& storage);

    bool load();
    bool save();

    // Participant operations
    int getOrCreateParticipant(const std::string& name, const std::string& email,
                               const std::string& phone, std::string& errorMessage);
    const Participant* findParticipantById(int participantId) const;
    const Participant* findParticipantByEmail(const std::string& email) const;
    std::vector<Participant> searchParticipantsByName(const std::string& name) const;
    std::vector<Participant> getAllParticipants() const;
    bool updateParticipant(int id, const std::string& name, const std::string& email,
                           const std::string& phone, std::string& errorMessage);

    // Registration operations
    int registerParticipant(int eventId, int participantId, std::string& errorMessage);
    bool cancelRegistration(int registrationId, std::string& errorMessage);
    bool markAttendance(int registrationId, bool attended, std::string& errorMessage);

    const Registration* findRegistrationById(int registrationId) const;
    std::vector<Registration> getRegistrationsForEvent(int eventId) const;
    std::vector<Registration> getRegistrationsForParticipant(int participantId) const;
    std::vector<Registration> getAllRegistrations() const;

    int getActiveRegistrationCount(int eventId) const;
    int getAttendedCount(int eventId) const;
    bool isParticipantRegistered(int eventId, int participantId) const;
    bool hasRegistrationsForEvent(int eventId) const;
};

} // namespace eventflow
