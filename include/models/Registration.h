#pragma once

#include <string>

namespace eventflow {

class Registration {
private:
    int id;
    int eventId;
    int participantId;
    bool attended;
    std::string registeredOn; // YYYY-MM-DD

public:
    Registration();
    Registration(int id, int eventId, int participantId, bool attended, std::string registeredOn);

    int getId() const;
    int getEventId() const;
    int getParticipantId() const;
    bool isAttended() const;
    const std::string& getRegisteredOn() const;

    void setAttended(bool attended);
    void setRegisteredOn(const std::string& date);

    bool isValid() const;
};

} // namespace eventflow
