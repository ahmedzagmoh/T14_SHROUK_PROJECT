#ifndef STORAGE_H
#define STORAGE_H

#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include "../models/User.h"
#include "../models/Entities.h"

class BaylineStorage {
public:
    std::vector<std::unique_ptr<User>> users;
    std::vector<std::string> validUniversityIds;
    std::vector<Vehicle> vehicles;
    std::vector<ParkingLot> lots;
    std::vector<ParkingPermit> permits;
    std::vector<GuestPass> guestPasses;
    std::vector<GateLog> gateLogs;
    std::vector<Violation> violations;
    std::vector<Payment> payments;

    BaylineStorage() {
        validUniversityIds = {
            "20256025", "20255020", "20255042", "20255107",
            "20240123", "FAC-101", "SEC-001", "ADM-001"
        };
    }

    bool isUniversityIdValid(const std::string& uniId) const {
        for (const auto& id : validUniversityIds) {
            if (id == uniId) return true;
        }
        return false;
    }

    User* findUserByEmail(const std::string& email) {
        for (auto& u : users) {
            if (u->getEmail() == email) return u.get();
        }
        return nullptr;
    }

    User* findUserById(const std::string& userId) {
        for (auto& u : users) {
            if (u->getUserId() == userId) return u.get();
        }
        return nullptr;
    }

    Vehicle* findVehicleByPlate(const std::string& plate) {
        for (auto& v : vehicles) {
            if (v.getPlateNumber() == plate) return &v;
        }
        return nullptr;
    }

    int countVehiclesByOwner(const std::string& ownerId) const {
        int count = 0;
        for (const auto& v : vehicles) {
            if (v.getOwnerId() == ownerId) count++;
        }
        return count;
    }

    ParkingLot* findLotById(const std::string& lotId) {
        for (auto& l : lots) {
            if (l.getLotId() == lotId) return &l;
        }
        return nullptr;
    }

    ParkingPermit* findPermitById(const std::string& permitId) {
        for (auto& p : permits) {
            if (p.getPermitId() == permitId) return &p;
        }
        return nullptr;
    }

    ParkingPermit* findPermitByCredential(const std::string& credential) {
        for (auto& p : permits) {
            if (p.getPlateNumber() == credential || (!p.getQRCode().empty() && p.getQRCode() == credential)) {
                return &p;
            }
        }
        return nullptr;
    }

    bool hasActivePermit(const std::string& ownerId) const {
        for (const auto& p : permits) {
            if (p.getOwnerId() == ownerId &&
                (p.getStatus() == PermitStatus::ACTIVE || p.getStatus() == PermitStatus::EXPIRING_SOON)) {
                return true;
            }
        }
        return false;
    }

    Violation* findViolationById(const std::string& violationId) {
        for (auto& v : violations) {
            if (v.getViolationId() == violationId) return &v;
        }
        return nullptr;
    }

    void saveSummaryToCSV(const std::string& folder = ".") const {
        std::ofstream uf(folder + "/users.csv");
        uf << "userId,universityId,fullName,email,role,status\n";
        for (const auto& u : users) {
            uf << u->getUserId() << "," << u->getUniversityId() << "," << u->getFullName()
               << "," << u->getEmail() << "," << u->getRoleName() << "," << toString(u->getAccountStatus()) << "\n";
        }

        std::ofstream vf(folder + "/vehicles.csv");
        vf << "plateNumber,ownerId,make,model,color\n";
        for (const auto& v : vehicles) {
            vf << v.getPlateNumber() << "," << v.getOwnerId() << "," << v.getMake()
               << "," << v.getModel() << "," << v.getColor() << "\n";
        }

        std::ofstream pf(folder + "/permits.csv");
        pf << "permitId,ownerId,plateNumber,lotId,type,status,qrCode\n";
        for (const auto& p : permits) {
            pf << p.getPermitId() << "," << p.getOwnerId() << "," << p.getPlateNumber()
               << "," << p.getLotId() << "," << toString(p.getPermitType())
               << "," << toString(p.getStatus()) << "," << p.getQRCode() << "\n";
        }

        std::ofstream gf(folder + "/gate_logs.csv");
        gf << "logId,plateNumber,gateName,lotId,direction,result,denialReason\n";
        for (const auto& g : gateLogs) {
            gf << g.getLogId() << "," << g.getPlateNumber() << "," << g.getGateName()
               << "," << g.getLotId() << "," << g.getDirection()
               << "," << toString(g.getResult()) << "," << g.getDenialReason() << "\n";
        }

        std::ofstream viof(folder + "/violations.csv");
        viof << "violationId,plateNumber,type,fineAmount,status\n";
        for (const auto& v : violations) {
            viof << v.getViolationId() << "," << v.getPlateNumber() << "," << toString(v.getViolationType())
                 << "," << v.getFineAmount() << "," << toString(v.getStatus()) << "\n";
        }
    }
};

#endif
