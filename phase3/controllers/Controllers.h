#ifndef CONTROLLERS_H
#define CONTROLLERS_H

#include <algorithm>
#include <cctype>
#include <ctime>
#include <memory>
#include <stdexcept>
#include <string>
#include "../data/Storage.h"
#include "../interfaces/Services.h"

class AuthController {
private:
    BaylineStorage& db;
    int nextId;

public:
    AuthController(BaylineStorage& storage) : db(storage), nextId(1) {}

    User* registerUser(const std::string& role, const std::string& uniId,
                       const std::string& name, const std::string& email,
                       const std::string& phone, const std::string& password) {
        if (!db.isUniversityIdValid(uniId)) {
            throw std::runtime_error("university ID not recognized");
        }
        if (db.findUserByEmail(email) != nullptr) {
            throw std::runtime_error("email already registered");
        }
        for (const auto& u : db.users) {
            if (u->getUniversityId() == uniId) {
                throw std::runtime_error("university ID already registered");
            }
        }

        std::string uid = "U-" + std::to_string(nextId++);
        if (role == "Student") {
            db.users.push_back(std::make_unique<Student>(uid, uniId, name, email, phone, password));
        } else if (role == "FacultyStaff") {
            db.users.push_back(std::make_unique<FacultyStaff>(uid, uniId, name, email, phone, password));
        } else if (role == "SecurityOfficer") {
            db.users.push_back(std::make_unique<SecurityOfficer>(uid, uniId, name, email, phone, password));
        } else if (role == "ParkingAdmin") {
            db.users.push_back(std::make_unique<ParkingAdmin>(uid, uniId, name, email, phone, password));
        } else {
            throw std::runtime_error("unknown user role");
        }
        return db.users.back().get();
    }

    User* login(const std::string& email, const std::string& password, std::time_t now) {
        User* user = db.findUserByEmail(email);
        if (!user) throw std::runtime_error("invalid credentials");
        if (user->isAccountLocked(now)) throw std::runtime_error("account locked");
        if (!user->login(email, password, now)) {
            if (user->getAccountStatus() == AccountStatus::LOCKED) {
                throw std::runtime_error("account locked for 15 minutes");
            }
            throw std::runtime_error("invalid credentials");
        }
        return user;
    }
};

class PermitController {
private:
    BaylineStorage& db;
    INotificationService& notifier;
    int nextPermitId;

public:
    PermitController(BaylineStorage& storage, INotificationService& notif)
        : db(storage), notifier(notif), nextPermitId(100) {}

    static bool isValidPlateFormat(const std::string& plate) {
        if (plate.size() < 3 || plate.size() > 10) return false;
        for (unsigned char c : plate) {
            if (!std::isalnum(c)) return false;
        }
        return true;
    }

    Vehicle& registerVehicle(const std::string& ownerId, const std::string& plate,
                             const std::string& make, const std::string& model, const std::string& color) {
        if (plate.empty() || make.empty() || model.empty() || color.empty()) {
            throw std::runtime_error("mandatory field missing");
        }
        if (!isValidPlateFormat(plate)) {
            throw std::runtime_error("plate format invalid (3-10 letters/digits, no spaces or symbols)");
        }
        if (db.countVehiclesByOwner(ownerId) >= 2) {
            throw std::runtime_error("maximum 2 vehicles per user");
        }
        if (db.findVehicleByPlate(plate) != nullptr) {
            throw std::runtime_error("plate number already registered");
        }
        db.vehicles.push_back(Vehicle(plate, ownerId, make, model, color));
        return db.vehicles.back();
    }

    ParkingPermit& applyForPermit(User* user, const std::string& plate,
                                  const std::string& lotId, PermitType type, const std::string& term) {
        Vehicle* v = db.findVehicleByPlate(plate);
        if (!v || v->getOwnerId() != user->getUserId()) {
            throw std::runtime_error("vehicle not registered to this user");
        }
        const std::vector<PermitType> eligible = user->getEligiblePermitTypes();
        if (std::find(eligible.begin(), eligible.end(), type) == eligible.end()) {
            throw std::runtime_error("permit type not allowed for this user role");
        }
        ParkingLot* lot = db.findLotById(lotId);
        if (lot == nullptr) {
            throw std::runtime_error("parking lot not found");
        }
        if (!lot->getIsActive()) {
            throw std::runtime_error("parking lot is not active");
        }
        if (!lot->allowsPermitType(type)) {
            throw std::runtime_error("parking lot does not allow this permit type");
        }
        for (const auto& p : db.permits) {
            if (p.getPlateNumber() == plate &&
                (p.getStatus() == PermitStatus::PENDING || p.getStatus() == PermitStatus::ACTIVE ||
                 p.getStatus() == PermitStatus::EXPIRING_SOON)) {
                throw std::runtime_error("permit already exists for this vehicle");
            }
        }
        std::string pid = "P-" + std::to_string(nextPermitId++);
        db.permits.push_back(ParkingPermit(pid, user->getUserId(), plate, lotId, type, term));
        return db.permits.back();
    }

    void approvePermit(User* actor, const std::string& permitId, int currentDay) {
        if (actor->getRoleName() != "ParkingAdmin") {
            throw std::runtime_error("insufficient privileges");
        }
        ParkingPermit* p = db.findPermitById(permitId);
        if (!p) throw std::runtime_error("permit not found");
        p->approve(currentDay);
        notifier.send(p->getOwnerId(), "Permit " + p->getPermitId() + " approved. QR: " + p->getQRCode());
    }

    void rejectPermit(User* actor, const std::string& permitId, const std::string& reason) {
        if (actor->getRoleName() != "ParkingAdmin") {
            throw std::runtime_error("insufficient privileges");
        }
        ParkingPermit* p = db.findPermitById(permitId);
        if (!p) throw std::runtime_error("permit not found");
        p->reject(reason);
        notifier.send(p->getOwnerId(), "Permit " + p->getPermitId() + " rejected: " + reason);
    }

    void runDailyExpiryJob(int currentDay) {
        for (auto& p : db.permits) {
            bool reminded = p.checkExpiryAndNotify(currentDay);
            if (reminded) {
                notifier.send(p.getOwnerId(), "Reminder: Permit " + p.getPermitId() + " expires in 7 days.");
            }
        }
    }
};

class GateController {
private:
    BaylineStorage& db;
    int nextLogId;

public:
    GateController(BaylineStorage& storage) : db(storage), nextLogId(1) {}

    ParkingLot& addParkingLot(User* actor, const std::string& lotId, const std::string& name,
                              const std::string& location, int capacity,
                              const std::vector<PermitType>& allowed) {
        if (actor->getRoleName() != "ParkingAdmin") {
            throw std::runtime_error("insufficient privileges");
        }
        if (db.findLotById(lotId) != nullptr) {
            throw std::runtime_error("parking lot ID already exists");
        }
        db.lots.push_back(ParkingLot(lotId, name, location, capacity, allowed));
        return db.lots.back();
    }

    // FR8: update lot capacity; availableSpaces is adjusted consistently.
    void updateParkingLotCapacity(User* actor, const std::string& lotId, int newCapacity) {
        if (actor->getRoleName() != "ParkingAdmin") {
            throw std::runtime_error("insufficient privileges");
        }
        ParkingLot* lot = db.findLotById(lotId);
        if (!lot) throw std::runtime_error("parking lot not found");
        lot->updateCapacity(newCapacity);
    }

    GateLog scanEntry(const std::string& credential, const std::string& lotId,
                      const std::string& gateName, int month, int day,
                      bool hardwareTimeout = false) {
        ParkingLot* lot = db.findLotById(lotId);
        std::string lid = "LOG-" + std::to_string(nextLogId++);
        std::string ts = "2026-" + std::to_string(month) + "-" + std::to_string(day);

        if (!lot || !lot->getIsActive()) {
            GateLog log(lid, credential, gateName, lotId, ts, "ENTRY", GateResult::DENIED, "lot unavailable");
            db.gateLogs.push_back(log);
            return log;
        }

        bool authorized = false;
        std::string plateForLog = credential;
        std::string failReason = "permit not valid";

        ParkingPermit* permit = db.findPermitByCredential(credential);
        if (permit) {
            plateForLog = permit->getPlateNumber();
            if (permit->getStatus() != PermitStatus::ACTIVE && permit->getStatus() != PermitStatus::EXPIRING_SOON) {
                failReason = "permit not valid";
            } else if (!permit->isValidForLot(*lot)) {
                failReason = "not authorized for this lot";
            } else {
                authorized = true;
            }
        } else {
            for (const auto& gp : db.guestPasses) {
                if (gp.validatePass(credential, lotId, month, day)) {
                    authorized = true;
                    break;
                }
            }
        }

        if (!authorized) {
            GateLog log(lid, plateForLog, gateName, lotId, ts, "ENTRY", GateResult::DENIED, failReason);
            db.gateLogs.push_back(log);
            return log;
        }

        if (!lot->hasAvailableSpace()) {
            GateLog log(lid, plateForLog, gateName, lotId, ts, "ENTRY", GateResult::DENIED, "lot full");
            db.gateLogs.push_back(log);
            return log;
        }

        if (hardwareTimeout) {
            GateLog log(lid, plateForLog, gateName, lotId, ts, "ENTRY", GateResult::DENIED, "HARDWARE_TIMEOUT");
            db.gateLogs.push_back(log);
            return log;
        }

        lot->decrementAvailableSpaces();
        GateLog log(lid, plateForLog, gateName, lotId, ts, "ENTRY", GateResult::ALLOWED, "");
        db.gateLogs.push_back(log);
        return log;
    }

    GateLog scanExit(const std::string& plate, const std::string& lotId,
                     const std::string& gateName, int month, int day) {
        ParkingLot* lot = db.findLotById(lotId);
        std::string lid = "LOG-" + std::to_string(nextLogId++);
        std::string ts = "2026-" + std::to_string(month) + "-" + std::to_string(day);

        if (lot) {
            lot->incrementAvailableSpaces();
        }
        GateLog log(lid, plate, gateName, lotId, ts, "EXIT", GateResult::ALLOWED, "");
        db.gateLogs.push_back(log);
        return log;
    }
};

class GuestPassController {
private:
    BaylineStorage& db;
    int nextPassId;

public:
    GuestPassController(BaylineStorage& storage) : db(storage), nextPassId(1) {}

    bool canIssuePass(const std::string& holderId, int month) const {
        int count = 0;
        for (const auto& gp : db.guestPasses) {
            if (gp.getHolderId() == holderId && gp.getVisitMonth() == month) {
                count++;
            }
        }
        return count < 3;
    }

    GuestPass& createGuestPass(User* holder, const std::string& guestPlate,
                               const std::string& lotId, int month, int day) {
        if (!db.hasActivePermit(holder->getUserId())) {
            throw std::runtime_error("active permit required");
        }
        if (!canIssuePass(holder->getUserId(), month)) {
            throw std::runtime_error("limit of 3 guest passes per month reached");
        }
        if (db.findLotById(lotId) == nullptr) {
            throw std::runtime_error("parking lot not found");
        }
        if (!PermitController::isValidPlateFormat(guestPlate)) {
            throw std::runtime_error("guest plate format invalid (3-10 letters/digits, no spaces or symbols)");
        }
        std::string gpid = "GP-" + std::to_string(nextPassId++);
        db.guestPasses.push_back(GuestPass(gpid, holder->getUserId(), guestPlate, lotId, month, day));
        return db.guestPasses.back();
    }
};

class ViolationController {
private:
    BaylineStorage& db;
    INotificationService& notifier;
    IPaymentGateway& gateway;
    int nextViolationId;
    int nextPaymentId;

public:
    ViolationController(BaylineStorage& storage, INotificationService& notif, IPaymentGateway& gw)
        : db(storage), notifier(notif), gateway(gw), nextViolationId(1), nextPaymentId(1) {}

    Violation& issueViolation(User* actor, const std::string& plate, ViolationType type,
                              const std::string& location, const std::string& photoUrl) {
        if (actor->getRoleName() != "SecurityOfficer") {
            throw std::runtime_error("insufficient privileges");
        }
        Vehicle* v = db.findVehicleByPlate(plate);
        if (!v) {
            throw std::runtime_error("unknown plate");
        }

        std::string vid = "V-" + std::to_string(nextViolationId++);
        Violation vio(vid, plate, v->getOwnerId(), actor->getUserId(), type,
                      location, "2026-12-18 10:00", photoUrl, "2026-12-25");

        bool sent = notifier.send(
            v->getOwnerId(),
            "Violation " + vid + " (" + toString(type) + "): " +
            std::to_string((int)vio.getFineAmount()) + " EGP, due 2026-12-25"
        );
        if (sent) {
            vio.markNotified();
        }

        db.violations.push_back(vio);
        return db.violations.back();
    }

    Payment payFine(const std::string& payerId, const std::string& violationId,
                    const std::string& cardNumber) {
        Violation* vio = db.findViolationById(violationId);
        if (!vio) throw std::runtime_error("violation not found");
        if (vio->getStatus() == ViolationStatus::PAID) {
            throw std::runtime_error("violation already paid");
        }

        std::string payId = "PAY-" + std::to_string(nextPaymentId++);
        Payment payment(payId, vio->getViolationId(), payerId, vio->getFineAmount(), "2026-12-18");

        std::string gwRef;
        if (gateway.charge(vio->getFineAmount(), cardNumber, gwRef)) {
            payment.markCompleted(gwRef);
            vio->markAsPaid();
        } else {
            payment.markFailed();
        }

        db.payments.push_back(payment);
        return payment;
    }
};

#endif
