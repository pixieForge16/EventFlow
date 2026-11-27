#pragma once

#include <string>

namespace eventflow {
namespace ui {

void clearScreen();
void printHeader(const std::string& title);
void printDivider(char ch = '-', int length = 60);
void printSuccess(const std::string& message);
void printError(const std::string& message);
void printInfo(const std::string& message);
void pausePrompt();

std::string readLine(const std::string& prompt);
int readInt(const std::string& prompt, int minVal = 0, int maxVal = 1000000);
double readDouble(const std::string& prompt, double minVal = 0.0, double maxVal = 10000000.0);
bool readBool(const std::string& prompt);

} // namespace ui
} // namespace eventflow
