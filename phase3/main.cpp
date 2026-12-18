#include <algorithm>
#include <cctype>
#include <ctime>
#include <stdexcept>
#include <iostream>
#include "controllers/Controllers.h"
#include "views/ConsoleView.h"

int main() {
    BaylineStorage db;
    ConsoleNotificationService notifier;
    MockPaymentGateway gateway;

    AuthController auth(db);
    PermitController permitCtrl(db, notifier);
    GateController gateCtrl(db);
    GuestPassController guestCtrl(db);
    ViolationController vioCtrl(db, notifier, gateway);
    ConsoleView view;

    User* admin = auth.registerUser("ParkingAdmin", "ADM-001", "Admin User", "admin@cu.edu.eg", "01000000001", "admin123");
    User* officer = auth.registerUser("SecurityOfficer", "SEC-001", "Officer Karim", "sec@cu.edu.eg", "01000000002", "sec123");
    User* student = auth.registerUser("Student", "20256025", "Ahmed Dosoki", "ahmed@cu.edu.eg", "01000000003", "pass123");

    gateCtrl.addParkingLot(admin, "L1", "Main Gate Student Lot", "North Campus", 50, { PermitType::STUDENT, PermitType::FACULTY_STAFF });

    int choice = -1;
    while (choice != 0) {
        view.showMainMenu();
        if (!(std::cin >> choice)) break;

        try {
            if (choice == 1) {
                view.showLots(db);
            } else if (choice == 2) {
                std::string plate, make, model, color;
                std::cout << "Plate (no spaces, e.g. ABC1234): "; std::cin >> plate;
                std::cout << "Make: "; std::cin >> make;
                std::cout << "Model: "; std::cin >> model;
                std::cout << "Color: "; std::cin >> color;
                Vehicle& v = permitCtrl.registerVehicle(student->getUserId(), plate, make, model, color);
                view.showMessage("Registered: " + v.getDetails());
            } else if (choice == 3) {
                std::string plate, lotId;
                std::cout << "Plate: "; std::cin >> plate;
                std::cout << "Lot ID (e.g. L1): "; std::cin >> lotId;
                ParkingPermit& p = permitCtrl.applyForPermit(student, plate, lotId, PermitType::STUDENT, "Fall2026");
                view.showMessage("Permit created: " + p.getPermitId() + " (" + toString(p.getStatus()) + ")");
            } else if (choice == 4) {
                std::string pid;
                int approveFlag;
                std::cout << "Permit ID: "; std::cin >> pid;
                std::cout << "1=Approve, 0=Reject: ";
                if (!(std::cin >> approveFlag)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    throw std::invalid_argument("enter 1 to approve or 0 to reject");
                }
                if (approveFlag == 1) {
                    permitCtrl.approvePermit(admin, pid, 1);
                    view.showMessage("Permit approved. QR: " + db.findPermitById(pid)->getQRCode());
                } else {
                    permitCtrl.rejectPermit(admin, pid, "documents incomplete");
                    view.showMessage("Permit rejected.");
                }
            } else if (choice == 5) {
                std::string cred, lotId, dir;
                std::cout << "Plate or QR: "; std::cin >> cred;
                std::cout << "Lot ID: "; std::cin >> lotId;
                std::cout << "Direction (ENTRY/EXIT): "; std::cin >> dir;
                std::transform(dir.begin(), dir.end(), dir.begin(),
                               [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
                if (dir != "ENTRY" && dir != "EXIT") {
                    throw std::invalid_argument("direction must be ENTRY or EXIT");
                }
                GateLog log = (dir == "EXIT")
                    ? gateCtrl.scanExit(cred, lotId, "Gate-1", 12, 18)
                    : gateCtrl.scanEntry(cred, lotId, "Gate-1", 12, 18);
                view.showMessage("Gate Result: " + toString(log.getResult()) + " " + log.getDenialReason());
            } else if (choice == 6) {
                std::string gPlate, lotId;
                std::cout << "Guest Plate: "; std::cin >> gPlate;
                std::cout << "Lot ID: "; std::cin >> lotId;
                GuestPass& gp = guestCtrl.createGuestPass(student, gPlate, lotId, 12, 18);
                view.showMessage("Guest pass created: " + gp.getPassId());
            } else if (choice == 7) {
                std::string plate;
                int typeIdx;
                std::cout << "Plate: "; std::cin >> plate;
                std::cout << "Type (0=NO_PERMIT, 1=WRONG_ZONE, 2=GUEST_OVERSTAY, 3=BLOCKING_ENTRANCE): ";
                if (!(std::cin >> typeIdx)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    throw std::invalid_argument("violation type must be a number between 0 and 3");
                }
                if (typeIdx < 0 || typeIdx > 3) {
                    throw std::invalid_argument("violation type must be between 0 and 3");
                }
                Violation& v = vioCtrl.issueViolation(officer, plate, static_cast<ViolationType>(typeIdx), "L1", "photo.jpg");
                view.showMessage("Violation " + v.getViolationId() + " issued. Fine: " + std::to_string((int)v.getFineAmount()) + " EGP");
            } else if (choice == 8) {
                std::string vid, card;
                std::cout << "Violation ID: "; std::cin >> vid;
                std::cout << "Test Card Number: "; std::cin >> card;
                Payment p = vioCtrl.payFine(student->getUserId(), vid, card);
                view.showMessage("Payment " + toString(p.getStatus()) + " | " + p.generateReceipt());
            } else if (choice == 9) {
                db.saveSummaryToCSV(".");
                view.showMessage("Saved users.csv, vehicles.csv, permits.csv, gate_logs.csv, violations.csv");
            }
        } catch (const std::exception& ex) {
            view.showMessage(std::string("Error: ") + ex.what());
        }
    }
    return 0;
}
