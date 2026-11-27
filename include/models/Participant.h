#pragma once

#include <string>

namespace eventflow {

class Participant {
private:
    int id;
    std::string name;
    std::string email;
    std::string phone;

public:
    Participant();
    Participant(int id, std::string name, std::string email, std::string phone);

    int getId() const;
    const std::string& getName() const;
    const std::string& getEmail() const;
    const std::string& getPhone() const;

    void setName(const std::string& name);
    void setEmail(const std::string& email);
    void setPhone(const std::string& phone);

    bool isValid() const;
};

} // namespace eventflow
