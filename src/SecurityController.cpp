
#include "SecurityController.h"

SecurityController::SecurityController(AccessVerificationSystem& system)
    : securityPersonnel(nullptr),
      accessSystem(system) {
}

void SecurityController::setOfficer(SecurityPersonnel& security) {
    securityPersonnel = &security;
}

// Scan QR Code
string SecurityController::scanQRCode(string qr, time_t now) {
    return securityPersonnel->scanQRCode(qr, accessSystem, now);
}

// Make Access Decision
bool SecurityController::makeAccessDecision(bool allowEntry) {
    return securityPersonnel->makeAccessDecision(allowEntry);
}

// View User Details
string SecurityController::viewUserDetails(const User& user) {
    return securityPersonnel->viewUserDetails(user);
}

// Record Violation
Violation SecurityController::recordViolation(
    string violationId,
    string plate,
    ViolationType type,
    string description) {

    return securityPersonnel->recordViolation(
        violationId, plate, type, description);
}

string SecurityController::viewPermitInformation(string qr) {
    ParkingPermit* permit = accessSystem.retrieveUserAndPermit(qr);
    if (permit == nullptr) return "QR code not recognized.";
    return permit->getPermitDetails();
}

ParkingPermit* SecurityController::findPermitByQR(string qr) {
    return accessSystem.retrieveUserAndPermit(qr);
}

string SecurityController::explainUnrecognizedQR(string qr) {
    return accessSystem.explainUnrecognized(qr);
}
