#ifndef FINE_H
#define FINE_H

#include <iostream>
#include <string>
#include <ctime>
#include "Enums.h"

using namespace std;

class Fine {
private:
    string fineId;
    string violationId;
    string userId;
    double amount;
    time_t issueDate;
    PaymentStatus paymentStatus;

public:
    Fine(string id, string vId, double fineAmount, string uId = "");

    void updatePaymentStatus(PaymentStatus status);
    string getFineDetails() const;
    double getAmount() const;
    string getFineId() const;
    string getUserId() const;
    PaymentStatus getPaymentStatus() const;
    string getViolationId() const;
    time_t getIssueDate() const;

    void restoreState(time_t savedIssueDate, PaymentStatus savedStatus);
};

#endif
