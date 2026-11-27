cmake_minimum_required(VERSION 3.16)
project(EventFlow LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

set(COMMON_SOURCES
    src/models/Event.cpp
    src/models/Participant.cpp
    src/models/Registration.cpp
    src/models/Expense.cpp
    src/utils/ValidationUtils.cpp
    src/storage/CsvStorage.cpp
    src/services/EventService.cpp
    src/services/RegistrationService.cpp
    src/services/ExpenseService.cpp
    src/services/ReportService.cpp
)

# Main Application Executable
add_executable(eventflow
    ${COMMON_SOURCES}
    src/ui/ConsoleUtils.cpp
    src/ui/Menu.cpp
    src/main.cpp
)

target_include_directories(eventflow PRIVATE include)

# Unit Tests Executable
add_executable(eventflow_tests
    ${COMMON_SOURCES}
    tests/test_main.cpp
)

target_include_directories(eventflow_tests PRIVATE include)
