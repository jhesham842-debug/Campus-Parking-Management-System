#include "SecurityPersonnel.h"
#include "AccessVerificationSystem.h"
#include "User.h"
#include "Violation.h"

SecurityPersonnel::SecurityPersonnel(string id, string n, string e,
                                     string password, string p)
    : StaffUser(id, n, e, password, p) {
}

string SecurityPersonnel::scanQRCode(string qr,
                                     AccessVerificationSystem& system,
                                     time_t now) {
    ParkingPermit* permit = system.retrieveUserAndPermit(qr);

    if (permit == nullptr) {
        return "QR code not recognized";
    }

    bool valid = system.verifyPermit(permit, now);

    return system.displayVerificationResult(valid);
}

bool SecurityPersonnel::makeAccessDecision(bool permitValid) {
    return permitValid;
}

string SecurityPersonnel::viewUserDetails(const User& u) const {
    return "User ID: " + u.getUserId() +
           "\nName: " + u.getName() +
           "\nEmail: " + u.getEmail();
}

Violation SecurityPersonnel::recordViolation(string violationId,
                                              string plate,
                                              ViolationType type,
                                              string desc) {
    return Violation(violationId, plate, type, desc);
}
