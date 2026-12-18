#include <cassert>
#include <ctime>
#include <iostream>
#include <stdexcept>
#include "../controllers/Controllers.h"

void test_AT01_RegistrationValidation() {
    BaylineStorage db;
    AuthController auth(db);

    User* u = auth.registerUser("Student", "20240123", "Test Student", "student@campus.edu.eg", "0100", "pass123");
    assert(u != nullptr);
    assert(u->getAccountStatus() == AccountStatus::ACTIVE);

    bool dupEmail = false;
    try { auth.registerUser("Student", "20256025", "Other", "student@campus.edu.eg", "0101", "pass123"); }
    catch (const std::runtime_error&) { dupEmail = true; }
    assert(dupEmail);

    bool badSis = false;
    try { auth.registerUser("Student", "99999999", "Fake", "fake@campus.edu.eg", "0102", "pass123"); }
    catch (const std::runtime_error&) { badSis = true; }
    assert(badSis);

    std::cout << "[PASS] AT-01 Registration validation (valid, duplicate email, invalid SIS ID)\n";
}

void test_AT02_LockoutRule() {
    BaylineStorage db;
    AuthController auth(db);
    auth.registerUser("Student", "20240123", "Ali", "ali@cu.edu.eg", "0101", "secret");

    std::time_t t0 = 100000;
    for (int i = 0; i < 5; i++) {
        bool threw = false;
        try { auth.login("ali@cu.edu.eg", "wrong", t0); }
        catch (const std::runtime_error&) { threw = true; }
        assert(threw);
    }

    bool lockedBlocked = false;
    try { auth.login("ali@cu.edu.eg", "secret", t0 + 60); }
    catch (const std::runtime_error&) { lockedBlocked = true; }
    assert(lockedBlocked);

    User* loggedIn = auth.login("ali@cu.edu.eg", "secret", t0 + 901);
    assert(loggedIn != nullptr);
    assert(loggedIn->getAccountStatus() == AccountStatus::ACTIVE);
    std::cout << "[PASS] AT-02 Login and 5-attempt / 15-min lockout\n";
}

void test_AT03_MaxTwoVehiclesAndUniquePlate() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);

    User* u1 = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "010", "pw");
    User* u2 = auth.registerUser("Student", "20255020", "Ali", "b@cu.edu.eg", "011", "pw");

    pCtrl.registerVehicle(u1->getUserId(), "ABC1234", "Toyota", "Corolla", "White");
    pCtrl.registerVehicle(u1->getUserId(), "XYZ5678", "Hyundai", "Elantra", "Silver");

    bool thirdRejected = false;
    try { pCtrl.registerVehicle(u1->getUserId(), "DEF9012", "Kia", "Cerato", "Black"); }
    catch (const std::runtime_error&) { thirdRejected = true; }
    assert(thirdRejected);

    bool dupRejected = false;
    try { pCtrl.registerVehicle(u2->getUserId(), "ABC1234", "Nissan", "Sunny", "Blue"); }
    catch (const std::runtime_error&) { dupRejected = true; }
    assert(dupRejected);
    std::cout << "[PASS] AT-03 2-vehicle cap and unique plate validation\n";
}

void test_AT05_PermitApprovalAndRejection() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    gCtrl.addParkingLot(admin, "L1", "Lot 1", "North", 10, { PermitType::STUDENT });

    pCtrl.registerVehicle(stu->getUserId(), "CAR1", "Toyota", "Yaris", "Red");
    pCtrl.registerVehicle(stu->getUserId(), "CAR2", "Honda", "Civic", "Gray");

    std::string p1 = pCtrl.applyForPermit(stu, "CAR1", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    std::string p2 = pCtrl.applyForPermit(stu, "CAR2", "L1", PermitType::STUDENT, "Fall2026").getPermitId();

    pCtrl.approvePermit(admin, p1, 1);
    assert(db.findPermitById(p1)->getStatus() == PermitStatus::ACTIVE);
    assert(!db.findPermitById(p1)->getQRCode().empty());

    pCtrl.rejectPermit(admin, p2, "documents incomplete");
    assert(db.findPermitById(p2)->getStatus() == PermitStatus::REJECTED);
    assert(db.findPermitById(p2)->getRejectionReason() == "documents incomplete");
    std::cout << "[PASS] AT-05 Admin permit approval (QR) and rejection reason\n";
}

void test_AT06_AT07_PermitExpiryReminderAndExpiration() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    gCtrl.addParkingLot(admin, "L1", "Lot 1", "North", 10, { PermitType::STUDENT });
    pCtrl.registerVehicle(stu->getUserId(), "EXP1", "Kia", "Picanto", "White");

    std::string pid = pCtrl.applyForPermit(stu, "EXP1", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, pid, 1);
    db.findPermitById(pid)->setExpiryDay(30);

    pCtrl.runDailyExpiryJob(23);
    assert(db.findPermitById(pid)->getStatus() == PermitStatus::EXPIRING_SOON);

    pCtrl.runDailyExpiryJob(31);
    assert(db.findPermitById(pid)->getStatus() == PermitStatus::EXPIRED);

    GateLog denied = gCtrl.scanEntry("EXP1", "L1", "Gate-1", 12, 31);
    assert(denied.getResult() == GateResult::DENIED);
    std::cout << "[PASS] AT-06 & AT-07 7-day reminder and permit expiration\n";
}

void test_AT10_GateValidationAndCapacity() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu1 = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    User* stu2 = auth.registerUser("Student", "20255042", "Beshoy", "b@cu.edu.eg", "012", "pw");

    gCtrl.addParkingLot(admin, "L1", "Small Lot", "East", 1, { PermitType::STUDENT });

    pCtrl.registerVehicle(stu1->getUserId(), "PLT1", "Kia", "Rio", "White");
    std::string p1 = pCtrl.applyForPermit(stu1, "PLT1", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, p1, 1);

    pCtrl.registerVehicle(stu2->getUserId(), "PLT2", "Opel", "Astra", "Black");
    std::string p2 = pCtrl.applyForPermit(stu2, "PLT2", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, p2, 1);

    GateLog g1 = gCtrl.scanEntry("PLT1", "L1", "Gate-A", 12, 18);
    assert(g1.getResult() == GateResult::ALLOWED);
    assert(db.findLotById("L1")->getFreeSpacesCount() == 0);

    GateLog g2 = gCtrl.scanEntry("PLT2", "L1", "Gate-A", 12, 18);
    assert(g2.getResult() == GateResult::DENIED);
    assert(g2.getDenialReason() == "lot full");

    gCtrl.scanExit("PLT1", "L1", "Gate-A", 12, 18);
    assert(db.findLotById("L1")->getFreeSpacesCount() == 1);
    std::cout << "[PASS] AT-09, AT-10, AT-11 Gate check, space counter, and gate logging\n";
}

void test_AT12_GuestPassMonthlyLimit() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);
    GuestPassController gpCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    gCtrl.addParkingLot(admin, "L1", "Main", "North", 20, { PermitType::STUDENT });
    pCtrl.registerVehicle(stu->getUserId(), "OWN1", "VW", "Golf", "Blue");
    std::string p1 = pCtrl.applyForPermit(stu, "OWN1", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, p1, 1);

    gpCtrl.createGuestPass(stu, "GST1000", "L1", 12, 10);
    gpCtrl.createGuestPass(stu, "GST2000", "L1", 12, 11);
    gpCtrl.createGuestPass(stu, "GST3000", "L1", 12, 12);

    bool fourthBlocked = false;
    try { gpCtrl.createGuestPass(stu, "GST4000", "L1", 12, 13); }
    catch (const std::runtime_error&) { fourthBlocked = true; }
    assert(fourthBlocked);
    std::cout << "[PASS] AT-12 Guest pass 3-per-month limit\n";
}

void test_AT14_AT16_FixedFinesAndPayment() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    MockPaymentGateway gw;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    ViolationController vCtrl(db, notif, gw);

    User* officer = auth.registerUser("SecurityOfficer", "SEC-001", "Sec", "s@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    pCtrl.registerVehicle(stu->getUserId(), "BAD1", "Ford", "Focus", "Gray");

    Violation& v = vCtrl.issueViolation(officer, "BAD1", ViolationType::BLOCKING_ENTRANCE, "Gate-1", "img.jpg");
    assert(v.getFineAmount() == 700.0);
    assert(v.getStatus() == ViolationStatus::UNPAID);

    Payment pay = vCtrl.payFine(stu->getUserId(), v.getViolationId(), "4111222233334444");
    assert(pay.getStatus() == PaymentStatus::COMPLETED);
    assert(db.findViolationById(v.getViolationId())->getStatus() == ViolationStatus::PAID);
    assert(!pay.getReceiptNumber().empty());
    std::cout << "[PASS] AT-13 to AT-16 Violation, fixed fine, notification, and payment receipt\n";
}

void test_AT04_ApplyForPermit() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu1 = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    User* stu2 = auth.registerUser("Student", "20255042", "Beshoy", "b@cu.edu.eg", "012", "pw");
    gCtrl.addParkingLot(admin, "L1", "Lot 1", "North", 10, { PermitType::STUDENT });
    pCtrl.registerVehicle(stu1->getUserId(), "ABC1234", "Toyota", "Yaris", "Red");

    // A: permit created, PENDING
    ParkingPermit& p = pCtrl.applyForPermit(stu1, "ABC1234", "L1", PermitType::STUDENT, "Fall2026");
    assert(p.getStatus() == PermitStatus::PENDING);

    // B: vehicle not registered to this user
    bool notOwner = false;
    try { pCtrl.applyForPermit(stu2, "ABC1234", "L1", PermitType::STUDENT, "Fall2026"); }
    catch (const std::runtime_error& e) { notOwner = std::string(e.what()) == "vehicle not registered to this user"; }
    assert(notOwner);

    // C: permit already exists for this vehicle
    bool duplicate = false;
    try { pCtrl.applyForPermit(stu1, "ABC1234", "L1", PermitType::STUDENT, "Fall2026"); }
    catch (const std::runtime_error& e) { duplicate = std::string(e.what()) == "permit already exists for this vehicle"; }
    assert(duplicate);
    std::cout << "[PASS] AT-04 Apply for permit (PENDING, not-owner rejected, duplicate rejected)\n";
}

void test_AT08_ParkingLotManagement() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");

    // A: lot saved with availableSpaces = capacity
    gCtrl.addParkingLot(admin, "L1", "Lot 1", "North", 100, { PermitType::STUDENT });
    assert(db.findLotById("L1")->getFreeSpacesCount() == 100);

    // Non-admin cannot manage lots
    bool denied = false;
    try { gCtrl.addParkingLot(stu, "L9", "X", "Y", 10, { PermitType::STUDENT }); }
    catch (const std::runtime_error&) { denied = true; }
    assert(denied);

    // B: capacity update keeps availableSpaces consistent
    gCtrl.updateParkingLotCapacity(admin, "L1", 120);
    assert(db.findLotById("L1")->getCapacity() == 120);
    assert(db.findLotById("L1")->getFreeSpacesCount() == 120);

    // C: capacity 0 or -5 rejected
    bool zero = false, negative = false;
    try { gCtrl.addParkingLot(admin, "L2", "Bad", "Z", 0, { PermitType::STUDENT }); }
    catch (const std::exception&) { zero = true; }
    try { gCtrl.addParkingLot(admin, "L3", "Bad", "Z", -5, { PermitType::STUDENT }); }
    catch (const std::exception&) { negative = true; }
    assert(zero && negative);
    assert(db.findLotById("L2") == nullptr && db.findLotById("L3") == nullptr);

    // D: cannot reduce capacity below current occupancy
    gCtrl.addParkingLot(admin, "L4", "Small", "East", 2, { PermitType::STUDENT });
    pCtrl.registerVehicle(stu->getUserId(), "PLT1", "Kia", "Rio", "White");
    pCtrl.registerVehicle(stu->getUserId(), "PLT2", "Opel", "Astra", "Black");
    std::string p1 = pCtrl.applyForPermit(stu, "PLT1", "L4", PermitType::STUDENT, "Fall2026").getPermitId();
    std::string p2 = pCtrl.applyForPermit(stu, "PLT2", "L4", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, p1, 1);
    pCtrl.approvePermit(admin, p2, 1);
    gCtrl.scanEntry("PLT1", "L4", "Gate-A", 12, 18);
    gCtrl.scanEntry("PLT2", "L4", "Gate-A", 12, 18);
    bool below = false;
    try { gCtrl.updateParkingLotCapacity(admin, "L4", 1); }
    catch (const std::exception& e) { below = std::string(e.what()) == "capacity below current occupancy"; }
    assert(below);
    assert(db.findLotById("L4")->getCapacity() == 2);
    std::cout << "[PASS] AT-08 Parking lot management (create, update capacity, invalid capacity, below occupancy)\n";
}

void test_PlateFormatValidation() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");

    const char* bad[] = { "bad!!", "AB", "WAYTOOLONGPLATE", "A B C" };
    for (const char* plate : bad) {
        bool rejected = false;
        try { pCtrl.registerVehicle(stu->getUserId(), plate, "Kia", "Rio", "White"); }
        catch (const std::runtime_error&) { rejected = true; }
        assert(rejected);
    }
    assert(db.countVehiclesByOwner(stu->getUserId()) == 0);
    pCtrl.registerVehicle(stu->getUserId(), "ABC1234", "Kia", "Rio", "White");
    assert(db.countVehiclesByOwner(stu->getUserId()) == 1);
    std::cout << "[PASS] FR3 Plate format validation (SRS UC-03 flow 2a)\n";
}

void test_ReviewFixes_PermitGateGuestChecks() {
    BaylineStorage db;
    ConsoleNotificationService notif;
    AuthController auth(db);
    PermitController pCtrl(db, notif);
    GateController gCtrl(db);
    GuestPassController gpCtrl(db);

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin", "adm@cu.edu.eg", "010", "pw");
    User* stu = auth.registerUser("Student", "20256025", "Ahmed", "a@cu.edu.eg", "011", "pw");
    gCtrl.addParkingLot(admin, "L1", "Lot 1", "North", 10, { PermitType::STUDENT });
    gCtrl.addParkingLot(admin, "L2", "Staff Lot", "South", 10, { PermitType::FACULTY_STAFF });
    pCtrl.registerVehicle(stu->getUserId(), "ABC1234", "Kia", "Rio", "White");

    auto rejects = [](auto fn, const std::string& msg) {
        try { fn(); } catch (const std::exception& e) { return std::string(e.what()) == msg; }
        return false;
    };

    // role check: a Student cannot request a FACULTY_STAFF permit
    assert(rejects([&] { pCtrl.applyForPermit(stu, "ABC1234", "L2", PermitType::FACULTY_STAFF, "Fall2026"); },
                   "permit type not allowed for this user role"));
    // lot must allow the permit type
    assert(rejects([&] { pCtrl.applyForPermit(stu, "ABC1234", "L2", PermitType::STUDENT, "Fall2026"); },
                   "parking lot does not allow this permit type"));
    // lot must be active
    db.findLotById("L1")->setActive(false);
    assert(rejects([&] { pCtrl.applyForPermit(stu, "ABC1234", "L1", PermitType::STUDENT, "Fall2026"); },
                   "parking lot is not active"));
    db.findLotById("L1")->setActive(true);

    // duplicate check also blocks EXPIRING_SOON permits
    std::string pid = pCtrl.applyForPermit(stu, "ABC1234", "L1", PermitType::STUDENT, "Fall2026").getPermitId();
    pCtrl.approvePermit(admin, pid, 1);
    pCtrl.runDailyExpiryJob(84);  // approved on day 1 + 90 days = expires day 91; 7 days before = day 84
    assert(db.findPermitById(pid)->getStatus() == PermitStatus::EXPIRING_SOON);
    assert(rejects([&] { pCtrl.applyForPermit(stu, "ABC1234", "L1", PermitType::STUDENT, "Fall2026"); },
                   "permit already exists for this vehicle"));

    // gate: PENDING permit is denied with "permit not valid"
    User* stu2 = auth.registerUser("Student", "20255042", "Beshoy", "b@cu.edu.eg", "012", "pw");
    pCtrl.registerVehicle(stu2->getUserId(), "PEND123", "Opel", "Astra", "Black");
    pCtrl.applyForPermit(stu2, "PEND123", "L1", PermitType::STUDENT, "Fall2026");
    GateLog g = gCtrl.scanEntry("PEND123", "L1", "Gate-A", 12, 18);
    assert(g.getResult() == GateResult::DENIED);
    assert(g.getDenialReason() == "permit not valid");

    // guest pass: unknown lot and bad plate are rejected
    assert(rejects([&] { gpCtrl.createGuestPass(stu, "GST1234", "NOLOT", 12, 18); }, "parking lot not found"));
    bool badPlate = false;
    try { gpCtrl.createGuestPass(stu, "bad!!", "L1", 12, 18); } catch (const std::runtime_error&) { badPlate = true; }
    assert(badPlate);
    gpCtrl.createGuestPass(stu, "GST1234", "L1", 12, 18);
    std::cout << "[PASS] Review fixes: permit role/lot checks, gate denial reason, guest pass input checks\n";
}

int main() {
    test_AT01_RegistrationValidation();
    test_AT02_LockoutRule();
    test_AT03_MaxTwoVehiclesAndUniquePlate();
    test_AT04_ApplyForPermit();
    test_AT05_PermitApprovalAndRejection();
    test_AT06_AT07_PermitExpiryReminderAndExpiration();
    test_AT08_ParkingLotManagement();
    test_AT10_GateValidationAndCapacity();
    test_AT12_GuestPassMonthlyLimit();
    test_AT14_AT16_FixedFinesAndPayment();
    test_PlateFormatValidation();
    test_ReviewFixes_PermitGateGuestChecks();
    std::cout << "\nAll 12 automated test suites passed.\n";
    return 0;
}
