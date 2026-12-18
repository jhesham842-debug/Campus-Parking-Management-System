#include "Fine.h"

Fine::Fine(string id, string vId, double fineAmount, string uId) {
    fineId = id;
    violationId = vId;
    userId = uId;
    amount = fineAmount;
    issueDate = time(nullptr);
    paymentStatus = PaymentStatus::UNPAID;
}

void Fine::updatePaymentStatus(PaymentStatus status) {
    paymentStatus = status;
}

string Fine::getFineDetails() const {
    return "Fine ID: " + fineId +
           "\nViolation ID: " + violationId +
           "\nAmount: " + to_string(amount);
}

double Fine::getAmount() const {
    return amount;
}

PaymentStatus Fine::getPaymentStatus() const {
    return paymentStatus;
}

string Fine::getFineId() const {
    return fineId;
}

string Fine::getUserId() const {
    return userId;
}

string Fine::getViolationId() const {
    return violationId;
}

time_t Fine::getIssueDate() const {
    return issueDate;
}

void Fine::restoreState(time_t savedIssueDate, PaymentStatus savedStatus) {
    issueDate = savedIssueDate;
    paymentStatus = savedStatus;
}
