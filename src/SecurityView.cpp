#include "SecurityView.h"
#include "QrSigner.h"
#include "ViewHelpers.h"
#include "Validation.h"
#include <iostream>
#include <ctime>

using namespace std;

SecurityView::SecurityView(SecurityController& s, ViolationController& v,
                           ParkingController& p, UserController& u,
                           VehicleController& veh)
    : security(s), violations(v), parking(p), users(u), vehicles(veh) {}

void SecurityView::printPermit(const ParkingPermit& permit) const {
    string zoneName;
    if (!permit.getZoneId().empty()) {
        ParkingZone* zone = parking.findZone(permit.getZoneId());
        zoneName = zone ? zone->getZoneName() : permit.getZoneId();
    }
    cout << ui::permitSummary(permit, zoneName, time(nullptr)) << "\n";
}

void SecurityView::printOwner(const string& userId) {
    User* owner = users.findUserById(userId);
    if (!owner) {
        cout << "Owner: not found (" << userId << ")\n";
        return;
    }
    cout << security.viewUserDetails(*owner)
         << "\nRole: " << owner->getRole() << "\n";
}

void SecurityView::submitViolation(const string& plate, ViolationType type,
                                   const string& description) {
    Violation* v = violations.addViolation(plate, type, description);
    if (v) {
        cout << "Violation recorded. ID: " << v->getViolationId()
             << " (waiting for administrator review)\n";
    } else {
        cout << "Could not record the violation.\n";
    }
}

// The QR text is a small multi-line card. Paste it whole: after the first line
// ("SMART CAMPUS PARKING PERMIT") the rest is read until the SIG= line.
static string readQrText(const string& prompt) {
    while (true) {
        string text = ui::readLine(prompt);
        if (validation::isBlank(text)) {
            cout << "QR code cannot be empty.\n";
            continue;
        }
        if (qrsign::trim(text) == qrsign::header()) {
            for (int i = 0; i < 20; ++i) {
                string line = ui::readLine("");
                text += "\n" + line;
                if (qrsign::trim(line).compare(0, 4, "SIG=") == 0) break;
            }
        }
        return text;
    }
}

void SecurityView::scanQR() {
    string qr = readQrText("Scan/enter QR code (paste the whole text): ");

    time_t now = time(nullptr);
    string result = security.scanQRCode(qr, now);
    bool granted = (result == "Access Granted");
    ParkingPermit* permit = security.findPermitByQR(qr);

    cout << "\nVerification result: " << result << "\n";
    if (!permit) {
        cout << security.explainUnrecognizedQR(qr) << "\n";
    } else {
        cout << "Signature: VALID (genuine permit QR)\n";
        cout << "\n--- Permit ---\n";
        printPermit(*permit);
        cout << "\n--- Owner ---\n";
        printOwner(permit->getOwnerId());
    }
    cout << (security.makeAccessDecision(granted) ? "\n>>> ENTRY ALLOWED\n"
                                                  : "\n>>> ENTRY DENIED\n");

    // A recognised permit that is no longer valid is a violation candidate.
    if (!granted && permit && permit->getStatus() == PermitStatus::APPROVED) {
        VisitorPermit* visitor = dynamic_cast<VisitorPermit*>(permit);
        ViolationType type = (visitor && visitor->isOverstaying(now))
                                 ? ViolationType::OVERSTAY
                                 : ViolationType::EXPIRED_PERMIT;
        if (ui::confirm("Record a " + ui::toString(type) + " violation for plate " +
                        permit->getPlateNumber() + "?")) {
            submitViolation(permit->getPlateNumber(), type,
                            "Permit " + permit->getPermitId() +
                            " is no longer valid at gate scan");
        }
    }
}

void SecurityView::viewPermitInformation() {
    string qr = readQrText("QR code (paste the whole text): ");
    ParkingPermit* permit = security.findPermitByQR(qr);
    if (!permit) {
        cout << "QR code not recognized.\n" << security.explainUnrecognizedQR(qr) << "\n";
        return;
    }
    cout << "\n--- Permit ---\n";
    printPermit(*permit);
    cout << "\n--- Owner ---\n";
    printOwner(permit->getOwnerId());
}

void SecurityView::lookUpOwnerByPlate() {
    string plate = ui::readLine("Vehicle plate: ");
    Vehicle* v = vehicles.findVehicleByPlate(plate);
    if (!v) {
        cout << "No registered vehicle with this plate.\n";
        return;
    }
    cout << "\n" << v->getVehicleDetails()
         << "\nRegistration status: " << ui::toString(v->getStatus())
         << "\n\n--- Owner ---\n";
    printOwner(v->getOwnerId());
}

void SecurityView::recordViolation() {
    string plate = ui::readValidated("Vehicle plate: ", [](const string& v) {
        return validation::isValidPlate(v) ? string() : validation::plateRule();
    });
    if (!vehicles.findVehicleByPlate(plate)) {
        cout << "Warning: this plate is not registered, so a fine cannot be "
                "issued to an owner.\n";
        if (!ui::confirm("Record the violation anyway?")) return;
    }

    cout << "Violation type:\n1. Wrong zone\n2. No permit\n3. Expired permit\n4. Overstay\n";
    string op = ui::readMenuChoice("Choose: ", "012345");
    ViolationType type;
    if (op == "1") type = ViolationType::WRONG_ZONE;
    else if (op == "2") type = ViolationType::NO_PERMIT;
    else if (op == "3") type = ViolationType::EXPIRED_PERMIT;
    else if (op == "4") type = ViolationType::OVERSTAY;
    else { cout << "Invalid type.\n"; return; }

    string desc = ui::readValidated("Description: ", [](const string& v) {
        return validation::isBlank(v) ? string("Description cannot be empty.") : string();
    });
    submitViolation(plate, type, desc);
}

void SecurityView::parkingStatus() {
    cout << "\nSIMULATED SENSOR DATA - NOT REAL HARDWARE\n";
    vector<ParkingZone> zones = parking.getAllZones();
    if (zones.empty()) {
        cout << "No parking zones configured.\n";
        return;
    }
    for (const ParkingZone& zone : zones) {
        cout << "\n" << zone.getZoneName() << " (" << zone.getZoneId() << ")"
             << "\nAvailable: " << zone.getAvailableSpaces()
             << "\nOccupied: " << zone.getOccupiedSpaces()
             << "\nOffline: " << zone.getOfflineSpaces()
             << "\nTotal: " << zone.getTotalSpaces() << "\n";
    }
    int available = parking.getTotalAvailableSpaces();
    cout << "\nTotal available spaces: " << available << "\n";
    if (available == 0) cout << "No available spaces currently.\n";
}

void SecurityView::run(SecurityPersonnel& officer) {
    security.setOfficer(officer);
    while (true) {
        ui::autosave();
        cout << "\n======= SECURITY PERSONNEL MENU =======\n"
             << "1. Record Violation\n"
             << "2. View Parking Status\n"
             << "0. Logout\n";
        string op = ui::readMenuChoice("Choose: ", "012");
        if (op == "1") recordViolation();
        else if (op == "2") parkingStatus();
        else if (op == "0") return;
        else cout << "Invalid option.\n";
    }
}
