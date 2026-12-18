#ifndef ACCESSVERIFICATIONSYSTEM_H
#define ACCESSVERIFICATIONSYSTEM_H

#include <iostream>
#include <string>
#include <ctime>
#include "Permit.h"
#include "PermitManager.h"

using namespace std;

class AccessVerificationSystem {
private:
    PermitManager& permitManager;

public:
    explicit AccessVerificationSystem(PermitManager& manager);

    // Finds the permit behind a scanned QR text. A signed QR must have a valid
    // signature AND be the permit's current QR (a rejected, renewed or
    // re-issued permit no longer matches), otherwise nothing is returned.
    ParkingPermit* retrieveUserAndPermit(string qr);

    // Short explanation for the guard when a QR was not recognised.
    string explainUnrecognized(string qr);

    bool verifyPermit(ParkingPermit* permit, time_t now);

    string displayVerificationResult(bool valid) const;
};

#endif
