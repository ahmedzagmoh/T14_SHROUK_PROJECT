#ifndef USER_H
#define USER_H

#include <ctime>
#include <functional>
#include <string>
#include <vector>
#include "Enums.h"

inline std::string hashPassword(const std::string& rawPassword) {
    std::hash<std::string> hasher;
    return "HASH_" + std::to_string(hasher(rawPassword));
}

class User {
protected:
    std::string userId;
    std::string universityId;
    std::string fullName;
    std::string email;
    std::string phoneNumber;
    AccountStatus accountStatus;

private:
    std::string passwordHash;
    int failedLoginAttempts;
    std::time_t lockoutUntil;

public:
    User(const std::string& uId,
         const std::string& uniId,
         const std::string& name,
         const std::string& mail,
         const std::string& phone,
         const std::string& rawPassword)
        : userId(uId),
          universityId(uniId),
          fullName(name),
          email(mail),
          phoneNumber(phone),
          accountStatus(AccountStatus::ACTIVE),
          passwordHash(hashPassword(rawPassword)),
          failedLoginAttempts(0),
          lockoutUntil(0) {}

    virtual ~User() {}

    virtual std::vector<PermitType> getEligiblePermitTypes() const = 0;
    virtual std::string getRoleName() const = 0;

    bool isAccountLocked(std::time_t now) {
        if (accountStatus == AccountStatus::LOCKED) {
            if (now >= lockoutUntil) {
                resetLockout();
                return false;
            }
            return true;
        }
        return false;
    }

    void incrementFailedAttempts(std::time_t now) {
        failedLoginAttempts++;
        if (failedLoginAttempts >= 5) {
            accountStatus = AccountStatus::LOCKED;
            lockoutUntil = now + (15 * 60);
        }
    }

    void resetLockout() {
        failedLoginAttempts = 0;
        lockoutUntil = 0;
        accountStatus = AccountStatus::ACTIVE;
    }

    bool login(const std::string& inputEmail, const std::string& inputPassword, std::time_t now) {
        if (inputEmail != email) return false;
        if (isAccountLocked(now)) return false;

        if (hashPassword(inputPassword) == passwordHash) {
            resetLockout();
            return true;
        }
        incrementFailedAttempts(now);
        return false;
    }

    std::string getUserId() const { return userId; }
    std::string getUniversityId() const { return universityId; }
    std::string getFullName() const { return fullName; }
    std::string getEmail() const { return email; }
    std::string getPhoneNumber() const { return phoneNumber; }
    std::string getPasswordHash() const { return passwordHash; }
    AccountStatus getAccountStatus() const { return accountStatus; }
    int getFailedLoginAttempts() const { return failedLoginAttempts; }
    std::time_t getLockoutUntil() const { return lockoutUntil; }
};

class Student : public User {
private:
    int academicYear;
    std::string faculty;

public:
    Student(const std::string& uId, const std::string& uniId, const std::string& name,
            const std::string& mail, const std::string& phone, const std::string& pass,
            int year = 2, const std::string& fac = "FCAI")
        : User(uId, uniId, name, mail, phone, pass), academicYear(year), faculty(fac) {}

    std::vector<PermitType> getEligiblePermitTypes() const override {
        return { PermitType::STUDENT };
    }

    std::string getRoleName() const override { return "Student"; }
    int getAcademicYear() const { return academicYear; }
    std::string getFaculty() const { return faculty; }
};

class FacultyStaff : public User {
private:
    std::string department;
    std::string staffRank;

public:
    FacultyStaff(const std::string& uId, const std::string& uniId, const std::string& name,
                 const std::string& mail, const std::string& phone, const std::string& pass,
                 const std::string& dept = "CS", const std::string& rank = "Lecturer")
        : User(uId, uniId, name, mail, phone, pass), department(dept), staffRank(rank) {}

    std::vector<PermitType> getEligiblePermitTypes() const override {
        return { PermitType::FACULTY_STAFF, PermitType::RESERVED };
    }

    std::string getRoleName() const override { return "FacultyStaff"; }
    std::string getDepartment() const { return department; }
    std::string getStaffRank() const { return staffRank; }
};

class SecurityOfficer : public User {
private:
    std::string badgeNumber;
    std::string assignedGate;

public:
    SecurityOfficer(const std::string& uId, const std::string& uniId, const std::string& name,
                    const std::string& mail, const std::string& phone, const std::string& pass,
                    const std::string& badge = "SEC-01", const std::string& gate = "Main Gate")
        : User(uId, uniId, name, mail, phone, pass), badgeNumber(badge), assignedGate(gate) {}

    std::vector<PermitType> getEligiblePermitTypes() const override {
        return {};
    }

    std::string getRoleName() const override { return "SecurityOfficer"; }
    std::string getBadgeNumber() const { return badgeNumber; }
    std::string getAssignedGate() const { return assignedGate; }
};

class ParkingAdmin : public User {
private:
    std::string adminLevel;

public:
    ParkingAdmin(const std::string& uId, const std::string& uniId, const std::string& name,
                 const std::string& mail, const std::string& phone, const std::string& pass,
                 const std::string& level = "Senior")
        : User(uId, uniId, name, mail, phone, pass), adminLevel(level) {}

    std::vector<PermitType> getEligiblePermitTypes() const override {
        return { PermitType::FACULTY_STAFF, PermitType::RESERVED };
    }

    std::string getRoleName() const override { return "ParkingAdmin"; }
    std::string getAdminLevel() const { return adminLevel; }
};

#endif
