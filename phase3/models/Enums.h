#ifndef ENUMS_H
#define ENUMS_H

#include <string>

enum class AccountStatus { ACTIVE, LOCKED };
enum class PermitType { STUDENT, FACULTY_STAFF, RESERVED };
enum class PermitStatus { PENDING, ACTIVE, REJECTED, EXPIRING_SOON, EXPIRED, SUSPEND };
enum class PassStatus { ACTIVE, USED, EXPIRED };
enum class GateResult { ALLOWED, DENIED };
enum class ViolationType { NO_PERMIT, WRONG_ZONE, GUEST_OVERSTAY, BLOCKING_ENTRANCE };
enum class ViolationStatus { ISSUED, UNPAID, PAID, OVERDUE };
enum class PaymentStatus { PENDING, COMPLETED, FAILED };

inline std::string toString(AccountStatus s) {
    return (s == AccountStatus::ACTIVE) ? "ACTIVE" : "LOCKED";
}

inline std::string toString(PermitType t) {
    if (t == PermitType::STUDENT) return "STUDENT";
    if (t == PermitType::FACULTY_STAFF) return "FACULTY_STAFF";
    return "RESERVED";
}

inline std::string toString(PermitStatus s) {
    switch (s) {
        case PermitStatus::PENDING: return "PENDING";
        case PermitStatus::ACTIVE: return "ACTIVE";
        case PermitStatus::REJECTED: return "REJECTED";
        case PermitStatus::EXPIRING_SOON: return "EXPIRING_SOON";
        case PermitStatus::EXPIRED: return "EXPIRED";
        case PermitStatus::SUSPEND: return "SUSPEND";
    }
    return "PENDING";
}

inline std::string toString(PassStatus s) {
    if (s == PassStatus::ACTIVE) return "ACTIVE";
    if (s == PassStatus::USED) return "USED";
    return "EXPIRED";
}

inline std::string toString(GateResult r) {
    return (r == GateResult::ALLOWED) ? "ALLOWED" : "DENIED";
}

inline std::string toString(ViolationType t) {
    switch (t) {
        case ViolationType::NO_PERMIT: return "NO_PERMIT";
        case ViolationType::WRONG_ZONE: return "WRONG_ZONE";
        case ViolationType::GUEST_OVERSTAY: return "GUEST_OVERSTAY";
        case ViolationType::BLOCKING_ENTRANCE: return "BLOCKING_ENTRANCE";
    }
    return "NO_PERMIT";
}

inline std::string toString(ViolationStatus s) {
    switch (s) {
        case ViolationStatus::ISSUED: return "ISSUED";
        case ViolationStatus::UNPAID: return "UNPAID";
        case ViolationStatus::PAID: return "PAID";
        case ViolationStatus::OVERDUE: return "OVERDUE";
    }
    return "ISSUED";
}

inline std::string toString(PaymentStatus s) {
    if (s == PaymentStatus::PENDING) return "PENDING";
    if (s == PaymentStatus::COMPLETED) return "COMPLETED";
    return "FAILED";
}

#endif
