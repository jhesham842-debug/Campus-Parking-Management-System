
#ifndef SECURITYCONTROLLER_H
#define SECURITYCONTROLLER_H

#include "SecurityPersonnel.h"
#include "AccessVerificationSystem.h"
#include "User.h"
#include "Violation.h"

class SecurityController {
private:
    SecurityPersonnel* securityPersonnel;   // the officer who is logged in
    AccessVerificationSystem& accessSystem;

public:
    explicit SecurityController(AccessVerificationSystem& system);

    // Called after a successful security login.
    void setOfficer(SecurityPersonnel& security);

    string scanQRCode(string qr, time_t now);
    string viewPermitInformation(string qr);
    ParkingPermit* findPermitByQR(string qr);
    string explainUnrecognizedQR(string qr);

    bool makeAccessDecision(bool allowEntry);

    string viewUserDetails(const User& user);

    Violation recordViolation(string violationId,
                              string plate,
                              ViolationType type,
                              string description);
};

#endif

