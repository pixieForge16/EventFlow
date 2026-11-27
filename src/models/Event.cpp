#include "models/Event.h"
#include "utils/ValidationUtils.h"

namespace eventflow {

Event::Event()
    : id(0), title(""), date(""), venue(""), capacity(0), feeInPaise(0), status("Active") {}

Event::Event(int id, std::string title, std::string date, std::string venue,
             int capacity, long long feeInPaise, std::string status)
    : id(id), title(std::move(title)), date(std::move(date)), venue(std::move(venue)),
      capacity(capacity), feeInPaise(feeInPaise), status(std::move(status)) {}

int Event::getId() const { return id; }
const std::string& Event::getTitle() const { return title; }
const std::string& Event::getDate() const { return date; }
const std::string& Event::getVenue() const { return venue; }
int Event::getCapacity() const { return capacity; }
long long Event::getFeeInPaise() const { return feeInPaise; }
double Event::getFeeInRupees() const { return utils::paiseToRupees(feeInPaise); }
const std::string& Event::getStatus() const { return status; }
bool Event::isActive() const { return status == "Active"; }

void Event::setTitle(const std::string& t) { title = t; }
void Event::setDate(const std::string& d) { date = d; }
void Event::setVenue(const std::string& v) { venue = v; }
void Event::setCapacity(int c) { capacity = c; }
void Event::setFeeInPaise(long long f) { feeInPaise = f; }
void Event::setFeeInRupees(double r) { feeInPaise = utils::rupeesToPaise(r); }
void Event::setStatus(const std::string& s) { status = s; }

bool Event::isValid() const {
    if (id <= 0) return false;
    if (utils::trim(title).empty()) return false;
    if (!utils::isValidDate(date)) return false;
    if (utils::trim(venue).empty()) return false;
    if (capacity <= 0) return false;
    if (feeInPaise < 0) return false;
    if (status != "Active" && status != "Cancelled") return false;
    return true;
}

} // namespace eventflow
