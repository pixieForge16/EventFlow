#include "models/Participant.h"
#include "utils/ValidationUtils.h"

namespace eventflow {

Participant::Participant() : id(0), name(""), email(""), phone("") {}

Participant::Participant(int id, std::string name, std::string email, std::string phone)
    : id(id), name(std::move(name)), email(std::move(email)), phone(std::move(phone)) {}

int Participant::getId() const { return id; }
const std::string& Participant::getName() const { return name; }
const std::string& Participant::getEmail() const { return email; }
const std::string& Participant::getPhone() const { return phone; }

void Participant::setName(const std::string& n) { name = n; }
void Participant::setEmail(const std::string& e) { email = e; }
void Participant::setPhone(const std::string& p) { phone = p; }

bool Participant::isValid() const {
    if (id <= 0) return false;
    if (utils::trim(name).empty()) return false;
    if (!utils::isValidEmail(email)) return false;
    if (!utils::isValidPhone(phone)) return false;
    return true;
}

} // namespace eventflow
