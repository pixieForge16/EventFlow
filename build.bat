@echo off
setlocal enabledelayedexpansion

echo ===================================================
echo             EventFlow Build Script
echo ===================================================

set CXX=g++
set CXXFLAGS=-std=c++17 -Wall -Wextra -pedantic -Iinclude -O2

echo Compiling EventFlow Application...
%CXX% %CXXFLAGS% ^
    src/models/Event.cpp ^
    src/models/Participant.cpp ^
    src/models/Registration.cpp ^
    src/models/Expense.cpp ^
    src/utils/ValidationUtils.cpp ^
    src/storage/CsvStorage.cpp ^
    src/services/EventService.cpp ^
    src/services/RegistrationService.cpp ^
    src/services/ExpenseService.cpp ^
    src/services/ReportService.cpp ^
    src/ui/ConsoleUtils.cpp ^
    src/ui/Menu.cpp ^
    src/main.cpp ^
    -o eventflow.exe

if %ERRORLEVEL% EQU 0 (
    echo [SUCCESS] eventflow.exe built successfully!
) else (
    echo [ERROR] Application compilation failed.
    exit /b %ERRORLEVEL%
)

echo.
echo Compiling EventFlow Unit Tests...
%CXX% %CXXFLAGS% ^
    src/models/Event.cpp ^
    src/models/Participant.cpp ^
    src/models/Registration.cpp ^
    src/models/Expense.cpp ^
    src/utils/ValidationUtils.cpp ^
    src/storage/CsvStorage.cpp ^
    src/services/EventService.cpp ^
    src/services/RegistrationService.cpp ^
    src/services/ExpenseService.cpp ^
    src/services/ReportService.cpp ^
    tests/test_main.cpp ^
    -o eventflow_tests.exe

if %ERRORLEVEL% EQU 0 (
    echo [SUCCESS] eventflow_tests.exe built successfully!
) else (
    echo [ERROR] Test compilation failed.
    exit /b %ERRORLEVEL%
)

echo.
echo Build complete! You can run:
echo   - eventflow_tests.exe (to run tests)
echo   - eventflow.exe (to start the application)
