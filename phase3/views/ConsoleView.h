#ifndef CONSOLE_VIEW_H
#define CONSOLE_VIEW_H

#include <iostream>
#include <string>
#include "../data/Storage.h"

class ConsoleView {
public:
    void showMainMenu() const {
        std::cout << "\n=== BAYLINE CAMPUS PARKING SYSTEM ===\n";
        std::cout << "1. View Parking Lots & Free Spaces\n";
        std::cout << "2. Register Vehicle\n";
        std::cout << "3. Apply for Permit\n";
        std::cout << "4. Approve / Reject Permit (Admin)\n";
        std::cout << "5. Scan Credential at Gate (Entry / Exit)\n";
        std::cout << "6. Create Guest Pass\n";
        std::cout << "7. Issue Violation (Security Officer)\n";
        std::cout << "8. Pay Fine\n";
        std::cout << "9. Export CSV Data Files\n";
        std::cout << "0. Exit\n";
        std::cout << "Choice: ";
    }

    void showLots(const BaylineStorage& db) const {
        std::cout << "\n--- Parking Lots ---\n";
        for (const auto& lot : db.lots) {
            std::cout << lot.getLotId() << " | " << lot.getName()
                      << " | Free: " << lot.getFreeSpacesCount()
                      << "/" << lot.getCapacity() << "\n";
        }
    }

    void showMessage(const std::string& msg) const {
        std::cout << ">> " << msg << "\n";
    }
};

#endif
