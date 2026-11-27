#include "models/Event.h"
#include "models/Participant.h"
#include "models/Registration.h"
#include "models/Expense.h"
#include "storage/CsvStorage.h"
#include "services/EventService.h"
#include "services/RegistrationService.h"
#include "services/ExpenseService.h"
#include "services/ReportService.h"
#include "utils/ValidationUtils.h"
#include <iostream>
#include <cassert>
#include <filesystem>

namespace fs = std::filesystem;
using namespace eventflow;

static int testsPassed = 0;
static int testsFailed = 0;

#define TEST_ASSERT(cond, msg) \
    do { \
        if (cond) { \
            testsPassed++; \
        } else { \
            std::cerr << "FAILED: " << msg << " (" << __FILE__ << ":" << __LINE__ << ")\n"; \
            testsFailed++; \
        } \
    } while (0)

void testEventValidation() {
    std::cout << "[RUNNING] testEventValidation...\n";
    std::string err;
    CsvStorage storage("test_data");
    EventService es(storage);

    // Empty title
    int id1 = es.createEvent("", "2027-02-18", "Main Auditorium", 100, 5000, err);
    TEST_ASSERT(id1 == -1, "Empty title should be rejected");

    // Invalid date
    int id2 = es.createEvent("TechFest", "2027-13-45", "Main Auditorium", 100, 5000, err);
    TEST_ASSERT(id2 == -1, "Invalid date format should be rejected");

    // Invalid capacity
    int id3 = es.createEvent("TechFest", "2027-02-18", "Main Auditorium", 0, 5000, err);
    TEST_ASSERT(id3 == -1, "Zero capacity should be rejected");

    // Negative fee
    int id4 = es.createEvent("TechFest", "2027-02-18", "Main Auditorium", 100, -500, err);
    TEST_ASSERT(id4 == -1, "Negative fee should be rejected");

    // Valid event
    int id5 = es.createEvent("TechFest 2027", "2027-02-18", "Main Auditorium", 2, 5000, err);
    TEST_ASSERT(id5 > 0, "Valid event creation should succeed");

    const Event* ev = es.findEventById(id5);
    TEST_ASSERT(ev != nullptr, "Created event should be found by ID");
    TEST_ASSERT(ev->getTitle() == "TechFest 2027", "Event title should match");
    TEST_ASSERT(ev->getCapacity() == 2, "Event capacity should match");
}

void testParticipantValidation() {
    std::cout << "[RUNNING] testParticipantValidation...\n";
    std::string err;
    CsvStorage storage("test_data");
    EventService es(storage);
    RegistrationService rs(es, storage);

    // Invalid email
    int p1 = rs.getOrCreateParticipant("Alice", "invalid-email", "9876543210", err);
    TEST_ASSERT(p1 == -1, "Invalid email should be rejected");

    // Invalid phone
    int p2 = rs.getOrCreateParticipant("Alice", "alice@example.com", "123", err);
    TEST_ASSERT(p2 == -1, "Invalid phone length should be rejected");

    // Valid participant
    int p3 = rs.getOrCreateParticipant("Alice", "alice@example.com", "9876543210", err);
    TEST_ASSERT(p3 > 0, "Valid participant should be accepted");

    // Participant deduplication by email
    int p4 = rs.getOrCreateParticipant("Alice Sharma", "alice@example.com", "9876543210", err);
    TEST_ASSERT(p4 == p3, "Same email should return existing participant ID");
}

void testCapacityAndDuplicateRegistration() {
    std::cout << "[RUNNING] testCapacityAndDuplicateRegistration...\n";
    std::string err;
    CsvStorage storage("test_data");
    EventService es(storage);
    RegistrationService rs(es, storage);

    // Create an event with capacity = 2
    int evId = es.createEvent("Workshop", "2027-03-10", "Lab 1", 2, 10000, err);
    TEST_ASSERT(evId > 0, "Workshop event creation");

    int p1 = rs.getOrCreateParticipant("User One", "user1@example.com", "9876543211", err);
    int p2 = rs.getOrCreateParticipant("User Two", "user2@example.com", "9876543212", err);
    int p3 = rs.getOrCreateParticipant("User Three", "user3@example.com", "9876543213", err);

    // Register 1st participant
    int reg1 = rs.registerParticipant(evId, p1, err);
    TEST_ASSERT(reg1 > 0, "Registration 1 should succeed");
    TEST_ASSERT(rs.getActiveRegistrationCount(evId) == 1, "Count should be 1");

    // Duplicate registration attempt for same event & participant
    int regDup = rs.registerParticipant(evId, p1, err);
    TEST_ASSERT(regDup == -1, "Duplicate registration should be rejected");

    // Register 2nd participant (fills capacity)
    int reg2 = rs.registerParticipant(evId, p2, err);
    TEST_ASSERT(reg2 > 0, "Registration 2 should succeed");
    TEST_ASSERT(rs.getActiveRegistrationCount(evId) == 2, "Count should be 2 (full)");

    // Register 3rd participant (should fail due to capacity)
    int reg3 = rs.registerParticipant(evId, p3, err);
    TEST_ASSERT(reg3 == -1, "Registration exceeding capacity should be rejected");

    // Unknown event ID
    int regUnknown = rs.registerParticipant(99999, p3, err);
    TEST_ASSERT(regUnknown == -1, "Registering for unknown event ID should fail");
}

void testAttendanceAndExpenses() {
    std::cout << "[RUNNING] testAttendanceAndExpenses...\n";
    std::string err;
    CsvStorage storage("test_data");
    EventService es(storage);
    RegistrationService rs(es, storage);
    ExpenseService exs(es, storage);

    int evId = es.createEvent("Hackathon", "2027-04-15", "Convention Center", 50, 20000, err);
    int p1 = rs.getOrCreateParticipant("Bob", "bob@example.com", "9123456780", err);
    int p2 = rs.getOrCreateParticipant("Charlie", "charlie@example.com", "9123456781", err);

    int r1 = rs.registerParticipant(evId, p1, err);
    rs.registerParticipant(evId, p2, err);

    // Attendance
    TEST_ASSERT(rs.markAttendance(r1, true, err), "Mark attendance PRESENT for Bob");
    TEST_ASSERT(rs.getAttendedCount(evId) == 1, "Attended count should be 1");

    // Expenses
    int exp1 = exs.addExpense(evId, "Prizes", "First Place Trophy", 50000, "2027-04-15", err);
    int exp2 = exs.addExpense(evId, "Catering", "Lunch boxes", 100000, "2027-04-15", err);
    TEST_ASSERT(exp1 > 0 && exp2 > 0, "Expenses logged successfully");
    TEST_ASSERT(exs.getTotalExpensesForEvent(evId) == 150000, "Total expenses should be 1500 INR in paise");

    // Negative expense
    int expBad = exs.addExpense(evId, "Misc", "Bad", -100, "2027-04-15", err);
    TEST_ASSERT(expBad == -1, "Negative expense must be rejected");
}

void testReportCalculations() {
    std::cout << "[RUNNING] testReportCalculations...\n";
    std::string err;
    CsvStorage storage("test_data");
    EventService es(storage);
    RegistrationService rs(es, storage);
    ExpenseService exs(es, storage);
    ReportService reps(es, rs, exs);

    // Event with fee = 50 INR (5000 paise), capacity = 10
    int evId = es.createEvent("Seminar", "2027-05-20", "Auditorium B", 10, 5000, err);

    // 2 participants registered
    int p1 = rs.getOrCreateParticipant("Dave", "dave@example.com", "9811122233", err);
    int p2 = rs.getOrCreateParticipant("Eve", "eve@example.com", "9811122234", err);
    int r1 = rs.registerParticipant(evId, p1, err);
    rs.registerParticipant(evId, p2, err);

    // 1 attended
    rs.markAttendance(r1, true, err);

    // 1 expense = 30 INR (3000 paise)
    exs.addExpense(evId, "Logistics", "Printing badges", 3000, "2027-05-20", err);

    auto summary = reps.generateEventSummary(evId);

    TEST_ASSERT(summary.capacity == 10, "Capacity should be 10");
    TEST_ASSERT(summary.registeredCount == 2, "Registered count should be 2");
    TEST_ASSERT(summary.availableSeats == 8, "Available seats should be 8");
    TEST_ASSERT(summary.attendedCount == 1, "Attended count should be 1");
    TEST_ASSERT(summary.absentCount == 1, "Absent count should be 1");
    TEST_ASSERT(summary.attendanceRate == 50.0, "Attendance rate should be 50%");
    TEST_ASSERT(summary.totalRevenuePaise == 10000, "Total revenue should be 100 INR (10000 paise)");
    TEST_ASSERT(summary.totalExpensePaise == 3000, "Total expense should be 30 INR (3000 paise)");
    TEST_ASSERT(summary.netBalancePaise == 7000, "Net balance should be 70 INR (7000 paise surplus)");
}

void testPersistenceAndCsvEscaping() {
    std::cout << "[RUNNING] testPersistenceAndCsvEscaping...\n";

    // Test CSV parser with quotes and commas
    std::string line = "1001,\"TechFest, Annual\",2027-02-18,\"Hall \"\"A\"\"\",250,50.00,Active";
    auto tokens = utils::parseCsvLine(line);
    TEST_ASSERT(tokens.size() == 7, "CSV parser split token count");
    TEST_ASSERT(tokens[1] == "TechFest, Annual", "CSV parsed field with comma inside quotes");
    TEST_ASSERT(tokens[3] == "Hall \"A\"", "CSV parsed escaped double quotes");

    std::string escaped = utils::escapeCsvField("Hello, \"World\"");
    TEST_ASSERT(escaped == "\"Hello, \"\"World\"\"\"", "CSV escaper quote wrapping");
}

int main() {
    std::cout << "==========================================\n";
    std::cout << "       EVENTFLOW UNIT TEST SUITE          \n";
    std::cout << "==========================================\n";

    // Clean test directory
    std::error_code ec;
    fs::remove_all("test_data", ec);
    fs::create_directories("test_data", ec);

    testEventValidation();
    testParticipantValidation();
    testCapacityAndDuplicateRegistration();
    testAttendanceAndExpenses();
    testReportCalculations();
    testPersistenceAndCsvEscaping();

    // Clean test directory after run
    fs::remove_all("test_data", ec);

    std::cout << "==========================================\n";
    std::cout << "RESULTS: " << testsPassed << " PASSED, " << testsFailed << " FAILED.\n";
    std::cout << "==========================================\n";

    return (testsFailed == 0) ? 0 : 1;
}
