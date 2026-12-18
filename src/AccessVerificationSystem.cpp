#include "AccessVerificationSystem.h"
#include "QrSigner.h"

AccessVerificationSystem::AccessVerificationSystem(PermitManager& manager)
    : permitManager(manager) {
}

ParkingPermit* AccessVerificationSystem::retrieveUserAndPermit(string qr) {
    qr = qrsign::normalize(qr);   // scanners/pasting may add spaces, \r or blank lines
    if (qr.empty()) {
        return nullptr;
    }

    // Signed QR codes: a forged or edited text fails here, before any lookup.
    if (qrsign::looksSigned(qr) && !qrsign::verifyPayload(qr)) {
        return nullptr;
    }

    for (ParkingPermit* permit : permitManager.getAllPermits()) {
        if (permit->getQRCode() == qr) {
            return permit;
        }
    }

    return nullptr;
}

string AccessVerificationSystem::explainUnrecognized(string qr) {
    qr = qrsign::normalize(qr);
    if (!qrsign::looksSigned(qr)) {
        return "This is not a Smart Campus Parking permit QR code.";
    }
    if (!qrsign::verifyPayload(qr)) {
        return "The signature is NOT valid: the QR text was edited, copied "
               "incompletely or forged. Do not allow entry on this code.";
    }
    return "The signature is genuine, but this is not the permit's current QR "
           "(it was replaced, rejected or renewed). Ask the owner for the "
           "current QR from View My Permits.";
}

bool AccessVerificationSystem::verifyPermit(ParkingPermit* permit, time_t now) {
    if (permit == nullptr) {
        return false;
    }

    return permit->isValid(now);
}

string AccessVerificationSystem::displayVerificationResult(bool valid) const {
    if (valid) {
        return "Access Granted";
    }

    return "Access Denied";
}
