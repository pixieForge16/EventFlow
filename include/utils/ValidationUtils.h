#pragma once

#include <string>
#include <vector>

namespace eventflow {
namespace utils {

bool isValidDate(const std::string& dateStr); // checks YYYY-MM-DD
bool isValidEmail(const std::string& email);
bool isValidPhone(const std::string& phone);
std::string trim(const std::string& str);
std::string toLower(const std::string& str);
std::string getCurrentDate();

// Money conversion helpers
long long rupeesToPaise(double rupees);
double paiseToRupees(long long paise);
std::string formatCurrency(long long paise);

// Robust CSV tokenization handling quotes and escaped quotes
std::vector<std::string> parseCsvLine(const std::string& line);
std::string escapeCsvField(const std::string& field);

} // namespace utils
} // namespace eventflow
