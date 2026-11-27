#include "ui/ConsoleUtils.h"
#include <iostream>
#include <limits>
#include <sstream>

namespace eventflow {
namespace ui {

void clearScreen() {
    // Portable console space or ANSI clear
    std::cout << "\n\n";
}

void printHeader(const std::string& title) {
    printDivider('=', 60);
    std::cout << "  " << title << "\n";
    printDivider('=', 60);
}

void printDivider(char ch, int length) {
    for (int i = 0; i < length; ++i) {
        std::cout << ch;
    }
    std::cout << "\n";
}

void printSuccess(const std::string& message) {
    std::cout << "[SUCCESS] " << message << "\n";
}

void printError(const std::string& message) {
    std::cout << "[ERROR] " << message << "\n";
}

void printInfo(const std::string& message) {
    std::cout << "[INFO] " << message << "\n";
}

void pausePrompt() {
    std::cout << "\nPress Enter to continue...";
    std::cin.clear();
    std::string dummy;
    std::getline(std::cin, dummy);
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int readInt(const std::string& prompt, int minVal, int maxVal) {
    while (true) {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);
        if (input.empty()) {
            std::cout << "Invalid input. Please enter an integer between "
                      << minVal << " and " << maxVal << ".\n";
            continue;
        }

        try {
            size_t idx = 0;
            int val = std::stoi(input, &idx);
            if (idx == input.length() && val >= minVal && val <= maxVal) {
                return val;
            }
        } catch (...) {}

        std::cout << "Invalid input. Please enter an integer between "
                  << minVal << " and " << maxVal << ".\n";
    }
}

double readDouble(const std::string& prompt, double minVal, double maxVal) {
    while (true) {
        std::cout << prompt;
        std::string input;
        std::getline(std::cin, input);
        if (input.empty()) {
            std::cout << "Invalid input. Please enter a valid number.\n";
            continue;
        }

        try {
            size_t idx = 0;
            double val = std::stod(input, &idx);
            if (idx == input.length() && val >= minVal && val <= maxVal) {
                return val;
            }
        } catch (...) {}

        std::cout << "Invalid number. Expected value between "
                  << minVal << " and " << maxVal << ".\n";
    }
}

bool readBool(const std::string& prompt) {
    while (true) {
        std::cout << prompt << " (y/n): ";
        std::string input;
        std::getline(std::cin, input);
        if (input == "y" || input == "Y" || input == "yes" || input == "1") return true;
        if (input == "n" || input == "N" || input == "no" || input == "0") return false;
        std::cout << "Please enter 'y' or 'n'.\n";
    }
}

} // namespace ui
} // namespace eventflow
