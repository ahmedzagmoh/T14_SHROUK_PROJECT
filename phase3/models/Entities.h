#ifndef ENTITIES_H
#define ENTITIES_H

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "Enums.h"

class Vehicle {
private:
    std::string plateNumber;
    std::string ownerId;
    std::string make;
    std::string model;
    std::string color;

public:
    Vehicle() {}
    Vehicle(const std::string& plate, const std::string& owner,
            const std::string& mk, const std::string& md, const std::string& clr)
        : plateNumber(plate), ownerId(owner), make(mk), model(md), color(clr) {}

    std::string getDetails() const {
        return plateNumber + " (" + color + " " + make + " " + model + ")";
    }

    bool operator==(const Vehicle& other) const {
        return plateNumber == other.plateNumber;
    }

    friend std::ostream& operator<<(std::ostream& out, const Vehicle& v) {
        out << v.getDetails();
        return out;
    }

    std::string getPlateNumber() const { return plateNumber; }
    std::string getOwnerId() const { return ownerId; }
    std::string getMake() const { return make; }
    std::string getModel() const { return model; }
    std::string getColor() const { return color; }
};

class ParkingLot {
private:
    std::string lotId;
    std::string name;
    std::string location;
    int capacity;
    int availableSpaces;
    std::vector<PermitType> allowedPermitTypes;
    bool isActive;

public:
    ParkingLot() : capacity(0), availableSpaces(0), isActive(true) {}

    ParkingLot(const std::string& id, const std::string& n, const std::string& loc,
               int cap, const std::vector<PermitType>& allowed, bool active = true)
        : lotId(id), name(n), location(loc), capacity(cap),
          availableSpaces(cap), allowedPermitTypes(allowed), isActive(active) {
        if (cap <= 0) {
            throw std::invalid_argument("capacity must be a positive number");
        }
    }

    bool hasAvailableSpace() const {
        return isActive && availableSpaces > 0;
    }

    void decrementAvailableSpaces() {
        if (availableSpaces > 0) availableSpaces--;
    }

    void incrementAvailableSpaces() {
        if (availableSpaces < capacity) availableSpaces++;
    }

    int getFreeSpacesCount() const {
        return availableSpaces;
    }

    bool allowsPermitType(PermitType type) const {
        return std::find(allowedPermitTypes.begin(), allowedPermitTypes.end(), type) != allowedPermitTypes.end();
    }

    // Changes capacity and keeps availableSpaces consistent with current occupancy.
    void updateCapacity(int newCapacity) {
        if (newCapacity <= 0) {
            throw std::invalid_argument("capacity must be a positive number");
        }
        int occupied = capacity - availableSpaces;
        if (newCapacity < occupied) {
            throw std::invalid_argument("capacity below current occupancy");
        }
        capacity = newCapacity;
        availableSpaces = capacity - occupied;
    }

    std::string getLotId() const { return lotId; }
    std::string getName() const { return name; }
    std::string getLocation() const { return location; }
    int getCapacity() const { return capacity; }
    bool getIsActive() const { return isActive; }
    void setActive(bool active) { isActive = active; }
};

class ParkingPermit {
private:
    std::string permitId;
    std::string ownerId;
    std::string plateNumber;
    std::string lotId;
    PermitType permitType;
    std::string term;
    int issueDay;
    int expiryDay;
    std::string qrCode;
    PermitStatus status;
    std::string rejectionReason;
    bool reminderSent;

public:
    ParkingPermit()
        : permitType(PermitType::STUDENT), issueDay(0), expiryDay(0),
          status(PermitStatus::PENDING), reminderSent(false) {}

    ParkingPermit(const std::string& id, const std::string& owner,
                  const std::string& plate, const std::string& lot,
                  PermitType type, const std::string& t)
        : permitId(id), ownerId(owner), plateNumber(plate), lotId(lot),
          permitType(type), term(t), issueDay(0), expiryDay(0),
          qrCode(""), status(PermitStatus::PENDING), rejectionReason(""),
          reminderSent(false) {}

    std::string generateQRCode() {
        qrCode = "QR-" + permitId + "-" + plateNumber;
        return qrCode;
    }

    void approve(int currentDay, int durationDays = 90) {
        status = PermitStatus::ACTIVE;
        issueDay = currentDay;
        expiryDay = currentDay + durationDays;
        rejectionReason = "";
        generateQRCode();
    }

    void reject(const std::string& reason) {
        status = PermitStatus::REJECTED;
        rejectionReason = reason;
        qrCode = "";
    }

    void suspend() { status = PermitStatus::SUSPEND; }
    void reinstate() { if (status == PermitStatus::SUSPEND) status = PermitStatus::ACTIVE; }
    void markExpired() { status = PermitStatus::EXPIRED; }

    bool isValidForLot(const ParkingLot& lot) const {
        if (status != PermitStatus::ACTIVE && status != PermitStatus::EXPIRING_SOON) {
            return false;
        }
        return (lot.getLotId() == lotId) && lot.allowsPermitType(permitType);
    }

    bool checkExpiryAndNotify(int currentDay) {
        if (status == PermitStatus::ACTIVE || status == PermitStatus::EXPIRING_SOON || status == PermitStatus::SUSPEND) {
            if (currentDay > expiryDay) {
                markExpired();
                return false;
            }
            if ((expiryDay - currentDay) == 7 && !reminderSent && status == PermitStatus::ACTIVE) {
                status = PermitStatus::EXPIRING_SOON;
                reminderSent = true;
                return true;
            }
        }
        return false;
    }

    std::string getPermitId() const { return permitId; }
    std::string getOwnerId() const { return ownerId; }
    std::string getPlateNumber() const { return plateNumber; }
    std::string getLotId() const { return lotId; }
    PermitType getPermitType() const { return permitType; }
    std::string getTerm() const { return term; }
    std::string getQRCode() const { return qrCode; }
    PermitStatus getStatus() const { return status; }
    std::string getRejectionReason() const { return rejectionReason; }
    int getExpiryDay() const { return expiryDay; }
    void setExpiryDay(int day) { expiryDay = day; }
};

class GuestPass {
private:
    std::string passId;
    std::string holderId;
    std::string guestPlateNumber;
    std::string lotId;
    int visitMonth;
    int visitDay;
    PassStatus status;

public:
    GuestPass() : visitMonth(1), visitDay(1), status(PassStatus::ACTIVE) {}

    GuestPass(const std::string& id, const std::string& holder,
              const std::string& plate, const std::string& lot,
              int month, int day)
        : passId(id), holderId(holder), guestPlateNumber(plate),
          lotId(lot), visitMonth(month), visitDay(day), status(PassStatus::ACTIVE) {}

    bool validatePass(const std::string& plate, const std::string& lot, int month, int day) const {
        return status == PassStatus::ACTIVE &&
               guestPlateNumber == plate &&
               lotId == lot &&
               visitMonth == month &&
               visitDay == day;
    }

    std::string getPassId() const { return passId; }
    std::string getHolderId() const { return holderId; }
    std::string getGuestPlateNumber() const { return guestPlateNumber; }
    std::string getLotId() const { return lotId; }
    int getVisitMonth() const { return visitMonth; }
    int getVisitDay() const { return visitDay; }
    PassStatus getStatus() const { return status; }
};

class GateLog {
private:
    std::string logId;
    std::string plateNumber;
    std::string gateName;
    std::string lotId;
    std::string timestamp;
    std::string direction;
    GateResult result;
    std::string denialReason;

public:
    GateLog() : result(GateResult::DENIED) {}

    GateLog(const std::string& id, const std::string& plate, const std::string& gate,
            const std::string& lot, const std::string& ts, const std::string& dir,
            GateResult res, const std::string& reason = "")
        : logId(id), plateNumber(plate), gateName(gate), lotId(lot),
          timestamp(ts), direction(dir), result(res), denialReason(reason) {}

    std::string getLogId() const { return logId; }
    std::string getPlateNumber() const { return plateNumber; }
    std::string getGateName() const { return gateName; }
    std::string getLotId() const { return lotId; }
    std::string getTimestamp() const { return timestamp; }
    std::string getDirection() const { return direction; }
    GateResult getResult() const { return result; }
    std::string getDenialReason() const { return denialReason; }
};

class Violation {
private:
    std::string violationId;
    std::string plateNumber;
    std::string ownerId;
    std::string officerId;
    ViolationType violationType;
    std::string location;
    std::string timestamp;
    std::string photoUrl;
    double fineAmount;
    std::string dueDate;
    ViolationStatus status;

public:
    Violation() : violationType(ViolationType::NO_PERMIT), fineAmount(0.0), status(ViolationStatus::ISSUED) {}

    Violation(const std::string& id, const std::string& plate, const std::string& owner,
              const std::string& officer, ViolationType type, const std::string& loc,
              const std::string& ts, const std::string& photo, const std::string& due)
        : violationId(id), plateNumber(plate), ownerId(owner), officerId(officer),
          violationType(type), location(loc), timestamp(ts), photoUrl(photo),
          fineAmount(calculateFine(type)), dueDate(due), status(ViolationStatus::ISSUED) {}

    static double calculateFine(ViolationType type) {
        switch (type) {
            case ViolationType::NO_PERMIT: return 500.0;
            case ViolationType::WRONG_ZONE: return 300.0;
            case ViolationType::GUEST_OVERSTAY: return 200.0;
            case ViolationType::BLOCKING_ENTRANCE: return 700.0;
        }
        return 0.0;
    }

    void markNotified() {
        if (status == ViolationStatus::ISSUED) {
            status = ViolationStatus::UNPAID;
        }
    }

    void markAsPaid() {
        status = ViolationStatus::PAID;
    }

    void markOverdue() {
        if (status == ViolationStatus::UNPAID) {
            status = ViolationStatus::OVERDUE;
        }
    }

    std::string getViolationId() const { return violationId; }
    std::string getPlateNumber() const { return plateNumber; }
    std::string getOwnerId() const { return ownerId; }
    ViolationType getViolationType() const { return violationType; }
    std::string getLocation() const { return location; }
    double getFineAmount() const { return fineAmount; }
    std::string getDueDate() const { return dueDate; }
    ViolationStatus getStatus() const { return status; }
};

class Payment {
private:
    std::string paymentId;
    std::string violationId;
    std::string payerId;
    double amount;
    std::string paymentDate;
    std::string gatewayReference;
    std::string receiptNumber;
    PaymentStatus status;

public:
    Payment() : amount(0.0), status(PaymentStatus::PENDING) {}

    Payment(const std::string& id, const std::string& vioId, const std::string& payer,
            double amt, const std::string& date)
        : paymentId(id), violationId(vioId), payerId(payer), amount(amt),
          paymentDate(date), gatewayReference(""), receiptNumber(""),
          status(PaymentStatus::PENDING) {}

    void markCompleted(const std::string& gwRef) {
        status = PaymentStatus::COMPLETED;
        gatewayReference = gwRef;
        receiptNumber = "RCPT-" + paymentId;
    }

    void markFailed() {
        status = PaymentStatus::FAILED;
    }

    std::string generateReceipt() const {
        if (status != PaymentStatus::COMPLETED) return "";
        return receiptNumber + " | Amount: " + std::to_string((int)amount) +
               " EGP | Date: " + paymentDate + " | Ref: " + gatewayReference;
    }

    std::string getPaymentId() const { return paymentId; }
    std::string getViolationId() const { return violationId; }
    std::string getReceiptNumber() const { return receiptNumber; }
    PaymentStatus getStatus() const { return status; }
    double getAmount() const { return amount; }
};

#endif
