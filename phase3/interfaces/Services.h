#ifndef SERVICES_H
#define SERVICES_H

#include <iostream>
#include <string>
#include <vector>

class INotificationService {
public:
    virtual ~INotificationService() {}
    virtual bool send(const std::string& userId, const std::string& message) = 0;
};

class IPaymentGateway {
public:
    virtual ~IPaymentGateway() {}
    virtual bool charge(double amount, const std::string& cardNumber, std::string& outRef) = 0;
};

class ConsoleNotificationService : public INotificationService {
public:
    std::vector<std::string> sentMessages;

    bool send(const std::string& userId, const std::string& message) override {
        std::string entry = "[Notify -> " + userId + "] " + message;
        sentMessages.push_back(entry);
        return true;
    }
};

class MockPaymentGateway : public IPaymentGateway {
private:
    bool forceFail;
    int txCounter;

public:
    MockPaymentGateway(bool fail = false) : forceFail(fail), txCounter(1000) {}

    void setForceFail(bool fail) { forceFail = fail; }

    bool charge(double amount, const std::string& cardNumber, std::string& outRef) override {
        if (forceFail || amount <= 0 || cardNumber.size() < 4) {
            return false;
        }
        txCounter++;
        outRef = "GW-TX-" + std::to_string(txCounter);
        return true;
    }
};

#endif
