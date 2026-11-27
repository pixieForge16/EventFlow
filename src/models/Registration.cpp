#include "models/Registration.h"
#include "utils/ValidationUtils.h"

namespace eventflow {

Registration::Registration()
    : id(0), eventId(0), participantId(0), attended(false), registeredOn("") {}

Registration::Registration(int id, int eventId, int participantId, bool attended, std::string registeredOn)
    : id(id), eventId(eventId), participantId(participantId), attended(attended), registeredOn(std::move(registeredOn)) {}

int Registration::getId() const { return id; }
int Registration::getEventId() const { return eventId; }
int Registration::getParticipantId() const { return participantId; }
bool Registration::isAttended() const { return attended; }
const std::string& Registration::getRegisteredOn() const { return registeredOn; }

void Registration::setAttended(bool att) { attended = att; }
void Registration::setRegisteredOn(const std::string& date) { registeredOn = date; }

bool Registration::isValid() const {
    if (id <= 0 || eventId <= 0 || participantId <= 0) return false;
    if (!utils::isValidDate(registeredOn)) return false;
    return true;
}

} // namespace eventflow
