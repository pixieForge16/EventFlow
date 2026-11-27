# EventFlow - College Event Management & Registration System

[![Language: C++17](https://img.shields.io/badge/Language-C%2B%2B17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![Build Tool: CMake](https://img.shields.io/badge/Build-CMake%20%7C%20GCC-green.svg)](https://cmake.org)
[![Tests: Passing](https://img.shields.io/badge/Tests-38%2F38%20Passing-brightgreen.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A modular, robust, object-oriented C++17 terminal application designed to streamline college event creation, attendee registration, attendance tracking, financial expense management, and reporting.

---

## 1. Project Overview & Problem Statement

College events are frequently coordinated using scattered spreadsheets, physical attendance sheets, and fragmented messaging groups. This leads to duplicate registrations, accidental overbooking beyond venue capacity, lost records, difficulty verifying attendance, and untracked expenditures.

**EventFlow** resolves these challenges with a single, dependable application providing:
* Centralized event administration with venue and capacity constraints.
* Automated participant registration with duplicate prevention and capacity enforcement.
* Real-time attendance verification (Present/Absent) with automatic rate calculations.
* Event-specific financial tracking (registration revenues vs. categorized expenses).
* Resilient CSV-based persistence featuring atomic file updates and quotation-safe parsing.

---

## 2. Architecture & C++ Concepts

```
                  +-------------------------------+
                  |     Terminal User Interface   |
                  |     (Menu.cpp, ConsoleUtils)  |
                  +---------------+---------------+
                                  |
                                  v
                  +-------------------------------+
                  |       Service Layer (OOP)     |
                  |   EventService, RegService,   |
                  |   ExpenseService, ReportSvc   |
                  +---------------+---------------+
                                  |
                   +--------------+--------------+
                   |                             |
                   v                             v
+-------------------------------+  +-------------------------------+
|      Domain Models (C++17)    |  |     Storage / Persistence     |
|   Event, Participant, Reg,    |  |       (CsvStorage.cpp,        |
|            Expense            |  |      Atomic File Writes)      |
+-------------------------------+  +---------------+---------------+
                                                   |
                                                   v
                                   +-------------------------------+
                                   |      Local CSV Database       |
                                   |  events.csv, participants.csv,|
                                   |  registrations.csv, expenses  |
                                   +-------------------------------+
```

### Core C++ Concepts Demonstrated
* **Encapsulation & OOP**: Private member fields protected behind validated accessors and constructors; clean separation of concerns.
* **STL Data Structures**: `std::vector` for record sequences, `std::string` manipulation, algorithms (`std::sort`, `std::find_if`).
* **Integer Financial Arithmetic**: Storing currency internally in integer **paise** (minor currency units) to eliminate IEEE 754 binary floating-point rounding errors.
* **Robust File Handling & Atomic Writes**: Updates are written to `.tmp` files before renaming to the target CSV to guard against corruption during interruptions.
* **Custom CSV Parser**: Handles quotation marks (`"..."`), escaped inner quotes (`""`), and embedded commas.
* **Input Validation & Safety**: Defends against non-numeric inputs for numeric fields (avoiding infinite loops) and validates email/phone formats.

---

## 3. Project Structure

```
EventFlow/
|-- include/
|   |-- models/
|   |   |-- Event.h
|   |   |-- Participant.h
|   |   |-- Registration.h
|   |   `-- Expense.h
|   |-- services/
|   |   |-- EventService.h
|   |   |-- RegistrationService.h
|   |   |-- ExpenseService.h
|   |   `-- ReportService.h
|   |-- storage/
|   |   `-- CsvStorage.h
|   |-- ui/
|   |   |-- ConsoleUtils.h
|   |   `-- Menu.h
|   `-- utils/
|       `-- ValidationUtils.h
|-- src/
|   |-- main.cpp
|   |-- models/
|   |-- services/
|   |-- storage/
|   |-- ui/
|   `-- utils/
|-- data/
|   |-- events.csv
|   |-- participants.csv
|   |-- registrations.csv
|   `-- expenses.csv
|-- tests/
|   `-- test_main.cpp
|-- CMakeLists.txt
|-- build.bat
|-- README.md
`-- .gitignore
```

---

## 4. Build and Run Instructions

### Prerequisites
* A C++17 compatible compiler (e.g., GCC/G++ 9+, Clang 10+, or MSVC 2019+).
* CMake 3.16+ (or use the provided batch script).

### Option A: Using the Build Script (Windows)
```cmd
.\build.bat
```
This compiles both `eventflow.exe` (main application) and `eventflow_tests.exe` (unit test suite).

### Option B: Using CMake
```bash
cmake -S . -B build
cmake --build build

# Run application:
# On Windows:
.\build\Debug\eventflow.exe
# On Linux / macOS:
./build/eventflow
```

### Option C: Direct Compilation with G++
```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude -O2 \
    src/models/*.cpp src/utils/*.cpp src/storage/*.cpp \
    src/services/*.cpp src/ui/*.cpp src/main.cpp -o eventflow
```

---

## 5. Running Unit Tests

EventFlow includes a test runner verifying input validation, capacity constraints, duplicate registration prevention, attendance marking, and financial calculations:

```cmd
.\eventflow_tests.exe
```

Expected output:
```
==========================================
       EVENTFLOW UNIT TEST SUITE          
==========================================
[RUNNING] testEventValidation...
[RUNNING] testParticipantValidation...
[RUNNING] testCapacityAndDuplicateRegistration...
[RUNNING] testAttendanceAndExpenses...
[RUNNING] testReportCalculations...
[RUNNING] testPersistenceAndCsvEscaping...
==========================================
RESULTS: 38 PASSED, 0 FAILED.
==========================================
```

---

## 6. Sample Workflow

1. **Add Event**:
   * Navigate to `1. Manage Events` -> `1. Add Event`.
   * Enter title (`TechFest 2027`), date (`2027-02-18`), venue (`Main Auditorium`), capacity (`250`), registration fee (`50`).
2. **Register Participant**:
   * Choose `2. Register Participant`.
   * Input Event ID `1001`, participant name, valid email, and phone.
   * If capacity is reached or if the participant is already registered for that event, registration is automatically rejected.
3. **Mark Attendance**:
   * Choose `4. Attendance` -> `1. Mark Attendance by Registration ID`.
   * Enter Registration ID and mark `PRESENT`.
4. **Log Expenses**:
   * Navigate to `5. Expense Management` -> `1. Add Expense`.
   * Enter category (e.g. `Logistics`), description (`Sound equipment`), amount (`1500.00`).
5. **Generate & Export Reports**:
   * Navigate to `6. Reports` -> `1. Detailed Event Summary Report` or `3. Export Report to CSV`.

---

## 7. Known Limitations & Future Roadmap

### Known Limitations
* **Single-Process Local Concurrency**: File-based CSV storage is designed for single-workstation use. Concurrent writers across networked drives require a central database.

### Future Roadmap
1. **Relational Database**: Transition from CSV persistence to SQLite / PostgreSQL.
2. **Graphical UI**: Port the interface to Qt / ImGui.
3. **QR Check-in**: Generate digital QR codes on registration tickets and scan with a webcam at event entry.
4. **REST API**: Decouple business logic behind a C++ REST API (e.g., Crow or Pistache) with role-based auth.

---

## 8. Resume Entry Template

> **EventFlow | C++17, STL, OOP, CMake, CSV File Persistence**  
> * Engineered an end-to-end college event management and registration system in C++17 featuring event scheduling, attendee registration with duplicate prevention, capacity enforcement, and expense tracking.  
> * Designed a layered architecture separating domain models, service business logic, and atomic CSV storage with quotation-safe tokenization.  
> * Developed an automated unit test suite with 100% pass rate validating business invariants, boundary conditions, and financial arithmetic.
