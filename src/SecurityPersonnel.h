#ifndef SECURITYPERSONNEL_H
#define SECURITYPERSONNEL_H

#include <iostream>
#include <string>
#include <ctime>
#include "Staff.h"
#include "Violation.h"

using namespace std;

class User;
class AccessVerificationSystem;

class SecurityPersonnel : public StaffUser {
public:
    SecurityPersonnel(string id, string n, string e,
                      string password, string p);

    StaffRole getRole() const override { return StaffRole::SECURITY; }

    string scanQRCode(string qr, AccessVerificationSystem& system, time_t now);

    bool makeAccessDecision(bool permitValid);

    string viewUserDetails(const User& u) const;

    Violation recordViolation(string violationId, string plate,
                              ViolationType type, string desc);
};

#endif
