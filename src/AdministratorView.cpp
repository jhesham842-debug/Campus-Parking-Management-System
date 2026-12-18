#include "AdministratorView.h"
#include "ViewHelpers.h"
#include "ParkingReport.h"
#include <iostream>

using namespace std;

AdministratorView::AdministratorView(VehicleController& v, PermitController& p,
    ViolationController& vio, ComplaintController& c, UserController& u,
    ParkingController& park)
    : vehicles(v), permits(p), violations(vio), complaints(c), users(u),
      parking(park), parkingAdmin(nullptr) {}

string AdministratorView::zoneNameFor(const ParkingPermit& permit) const {
    if (permit.getZoneId().empty()) return "";
    ParkingZone* zone = parking.findZone(permit.getZoneId());
    return zone ? zone->getZoneName() : permit.getZoneId();
}

string AdministratorView::ownerLabel(const string& userId) const {
    User* owner = users.findUserById(userId);
    if (!owner) return userId.empty() ? "unknown" : userId;
    return owner->getName() + " (" + owner->getUserId() + ", " +
           ui::toString(owner->getCategory()) + ")";
}

void AdministratorView::printViolation(const Violation& v) {
    cout << "\n" << v.getViolationDetails()
         << "\nType: " << ui::toString(v.getViolationType())
         << "\nStatus: " << ui::toString(v.getStatus())
         << "\nDate: " << ui::formatDate(v.getViolationDate()) << "\n";
}

// ------------------------------------------------------------------ users

void AdministratorView::viewUsers() {
    vector<User*> list = users.getAllUsers();
    if (list.empty()) {
        cout << "No registered users.\n";
        return;
    }
    cout << "\n--- Registered Users (" << list.size() << ") ---\n";
    for (const User* u : list) {
        cout << u->getUserId() << " | " << u->getName() << " | " << u->getEmail()
             << " | " << u->getRole()
             << " | " << (u->isActive() ? "ACTIVE" : "SUSPENDED") << "\n";
    }
}

// --------------------------------------------------------------- vehicles

void AdministratorView::reviewVehicles() {
    vector<Vehicle> pending = vehicles.getVehiclesByStatus(RegistrationStatus::PENDING);
    if (pending.empty()) {
        cout << "No pending vehicle registrations.\n";
        return;
    }
    cout << pending.size() << " pending vehicle registration(s).\n";

    for (const Vehicle& copy : pending) {
        Vehicle* v = vehicles.findVehicleByPlate(copy.getPlateNumber());
        if (!v) continue;

        cout << "\n" << v->getVehicleDetails()
             << "\nOwner: " << ownerLabel(v->getOwnerId()) << "\n";
        string op = ui::readMenuChoice("1. Approve  2. Reject  0. Skip: ", "120");
        if (op == "1") {
            parkingAdmin->reviewVehicle(*v, true, "");
            cout << "Vehicle approved.\n";
        } else if (op == "2") {
            string reason = ui::readValidated("Rejection reason: ", [](const string& v) { return ui::requiredText(v, "Rejection reason"); });
            parkingAdmin->reviewVehicle(*v, false, reason);
            cout << "Vehicle rejected.\n";
        } else if (op != "0") {
            cout << "Invalid option - vehicle skipped.\n";
        }
    }
}

// ---------------------------------------------------------------- permits

void AdministratorView::reviewPermits() {
    vector<ParkingPermit*> pending = permits.getPermitsByStatus(PermitStatus::PENDING);
    if (pending.empty()) {
        cout << "No pending permit applications.\n";
        return;
    }
    cout << pending.size() << " pending permit application(s).\n";

    for (ParkingPermit* p : pending) {
        RegularPermit* renewal = dynamic_cast<RegularPermit*>(p);
        if (renewal && renewal->isRenewalRequest()) {
            cout << "\n========== RENEWAL REQUEST ==========\n"
                 << "Permit ID: " << p->getPermitId()
                 << "\nUser Name: " << ownerLabel(p->getOwnerId())
                 << "\nVehicle Plate: " << p->getPlateNumber()
                 << "\nPermit Type: REGULAR"
                 << "\nCurrent Expiry Date: " << ui::formatDate(p->getExpiryDate())
                 << "\nRequested Academic Year: " << renewal->getRequestedAcademicYear()
                 << "\nRequest Status: PENDING\n";
        } else {
            cout << "\n" << ui::permitSummary(*p, zoneNameFor(*p), time(nullptr))
                 << "\nOwner: " << ownerLabel(p->getOwnerId()) << "\n";
        }
        string op = ui::readMenuChoice("1. Approve  2. Reject  0. Skip: ", "120");

        if (op == "1") {
            if (!permits.approvePermit(p->getPermitId())) {
                cout << "Could not approve this permit.\n";
                continue;
            }
            User* owner = users.findUserById(p->getOwnerId());
            ParkingZone* zone = owner ? parking.findZoneForCategory(owner->getCategory()) : nullptr;
            if (zone && permits.assignZone(p->getPermitId(), zone->getZoneId())) {
                cout << "Permit approved and assigned to " << zone->getZoneName() << ".\n";
            } else {
                cout << "Permit approved, but no parking zone is configured for "
                        "this user's category.\n";
            }
            // Save immediately so the QR verification server can see the new
            // permit and token right away (not only when the menu is shown again).
            ui::autosave();
            cout << "QR code generated successfully for the user.\n"
                 << "The user can find it in: User Dashboard -> View My Permits.\n"
                 << "Please ask the user to show that QR code to Security for scanning.\n";
        } else if (op == "2") {
            string reason = ui::readValidated("Rejection reason: ", [](const string& v) { return ui::requiredText(v, "Rejection reason"); });
            cout << (permits.rejectPermit(p->getPermitId(), reason)
                         ? "Permit rejected.\n" : "Could not reject this permit.\n");
            ui::autosave();
        } else if (op != "0") {
            cout << "Invalid option - permit skipped.\n";
        }
    }
}

void AdministratorView::viewAllPermits() {
    vector<ParkingPermit*> list = permits.getAllPermits();
    if (list.empty()) {
        cout << "No permits have been submitted.\n";
        return;
    }
    time_t now = time(nullptr);
    const string line(60, '-');
    cout << "\nTotal permits: " << list.size() << "\n" << line << "\n";
    for (const ParkingPermit* p : list) {
        cout << ui::permitAdminCard(*p, zoneNameFor(*p), ownerLabel(p->getOwnerId()), now)
             << "\n" << line << "\n";
    }
}

// ------------------------------------------------------------- violations

void AdministratorView::viewViolations() {
    vector<Violation> list = violations.getAllViolations();
    if (list.empty()) {
        cout << "No violations recorded.\n";
        return;
    }
    for (const Violation& v : list) printViolation(v);
}

void AdministratorView::reviewViolations() {
    vector<Violation> all = violations.getAllViolations();
    vector<Violation> recorded;
    for (const Violation& v : all) {
        if (v.getStatus() == ViolationStatus::RECORDED) recorded.push_back(v);
    }
    if (recorded.empty()) {
        cout << "No violations are waiting for review.\n";
        return;
    }
    cout << recorded.size() << " violation(s) waiting for review.\n";

    for (const Violation& v : recorded) {
        printViolation(v);
        string op = ui::readMenuChoice("1. Confirm  2. Reject  0. Skip: ", "120");
        if (op != "1" && op != "2") {
            if (op != "0") cout << "Invalid option - violation skipped.\n";
            continue;
        }

        bool confirmed = (op == "1");
        if (!violations.reviewViolation(v.getViolationId(), confirmed)) {
            cout << "Could not review this violation.\n";
            continue;
        }
        cout << (confirmed ? "Violation confirmed.\n" : "Violation rejected.\n");

        if (confirmed) {
            Fine* fine = violations.processFine(v.getViolationId());
            if (fine) {
                cout << "Fine issued:\n" << fine->getFineDetails() << "\n";
            } else {
                cout << "No fine was issued: the plate is not linked to a "
                        "registered vehicle, or a fine already exists.\n";
            }
        }
    }
}

// ------------------------------------------------------------------ fines

void AdministratorView::manageFines() {
    while (true) {
        vector<Fine> list = violations.getAllFines();
        if (list.empty()) {
            cout << "No fines have been generated.\n";
            return;
        }
        cout << "\n--- Fines ---\n";
        for (const Fine& f : list) {
            cout << "\n" << f.getFineDetails()
                 << "\nOwner: " << ownerLabel(f.getUserId())
                 << "\nPayment status: " << ui::toString(f.getPaymentStatus()) << "\n";
        }

        string id = ui::readValidated("\nFine ID to update (Enter to go back): ", [this](const string& v) {
            if (v.empty()) return string();
            for (const Fine& f : violations.getAllFines()) if (f.getFineId() == v) return string();
            return string("Fine ID not found.");
        });
        if (id.empty()) return;

        string op = ui::readMenuChoice("1. Mark as PAID  2. Mark as UNPAID  0. Cancel: ", "120");
        PaymentStatus status;
        if (op == "1") status = PaymentStatus::PAID;
        else if (op == "2") status = PaymentStatus::UNPAID;
        else continue;

        cout << (violations.updateFinePaymentStatus(id, status)
                     ? "Payment status updated.\n" : "Fine ID not found.\n");
    }
}

// ------------------------------------------------------------- complaints

void AdministratorView::manageComplaints() {
    while (true) {
        const ComplaintStatus order[] = {
            ComplaintStatus::SUBMITTED, ComplaintStatus::IN_REVIEW,
            ComplaintStatus::RESOLVED
        };
        int total = 0;
        cout << "\n--- Complaints ---\n";
        for (ComplaintStatus s : order) {
            for (const Complaint& c : complaints.getComplaintsByStatus(s)) {
                cout << "\n" << c.getComplaintDetails()
                     << "\nStatus: " << ui::toString(c.getStatus()) << "\n";
                ++total;
            }
        }
        if (total == 0) {
            cout << "No complaints have been submitted.\n";
            return;
        }

        // Read a complete line so Enter can leave this screen immediately.
        // Invalid IDs stay in this loop and can be retried without leaving
        // unread characters in the input buffer.
        string id = ui::readLine("\nComplaint ID to handle (Enter to go back): ");
        if (id.empty()) return;

        Complaint* c = complaints.findComplaintById(id);
        if (!c) {
            cout << "Invalid Complaint ID. Please try again.\n";
            continue;
        }

        if (c->getStatus() == ComplaintStatus::SUBMITTED) {
            string response = ui::readValidated("Response (moves it to IN_REVIEW): ", [](const string& v) { return ui::requiredText(v, "Response"); });
            if (complaints.reviewComplaint(id, ComplaintStatus::IN_REVIEW, response)) {
                cout << "Complaint is now in review.\n";
            } else {
                cout << "Unable to update complaint. Please try again.\n";
                continue;
            }
        } else if (c->getStatus() == ComplaintStatus::IN_REVIEW) {
            string response = ui::readValidated("Resolution response: ", [](const string& v) { return ui::requiredText(v, "Resolution response"); });
            if (complaints.reviewComplaint(id, ComplaintStatus::RESOLVED, response)) {
                cout << "Complaint resolved.\n";
            } else {
                cout << "Unable to update complaint. Please try again.\n";
                continue;
            }
        } else {
            cout << "This complaint is already resolved.\n";
        }

        // One complaint action is complete: return to the administrator menu.
        return;
    }
}

// ----------------------------------------------------------------- report

void AdministratorView::generateReport() {
    int month = 0, year = 0;
    ui::readValidated("Month (1-12): ", [&month](const string& v) {
        return ui::parseInt(v, month) && month >= 1 && month <= 12
            ? string() : "Month must be a number from 1 to 12.";
    });
    ui::readValidated("Year (2000-2100): ", [&year](const string& v) {
        return ui::parseInt(v, year) && year >= 2000 && year <= 2100
            ? string() : "Year must be between 2000 and 2100.";
    });

    ParkingReport report("R-" + to_string(month) + "-" + to_string(year));
    report.collectParkingData(month, year,
                              violations.countViolationsByMonth(month, year),
                              complaints.countBySubmissionMonth(month, year));
    cout << "\n" << report.generateMonthlyReport() << "\n";
}

void AdministratorView::monitorParkingSensors() {
    cout << "\n=== AUTOMATIC PARKING SENSOR MONITOR ===\n"
         << "SIMULATED SENSOR DATA - NOT REAL HARDWARE\n";
    const vector<ParkingZone> zones = parking.getAllZones();
    for (const ParkingZone& zone : zones) {
        cout << "\n" << zone.getZoneName() << " (" << zone.getZoneId() << ")"
             << " | Total: " << zone.getTotalSpaces()
             << " | Available: " << zone.getAvailableSpaces()
             << " | Occupied: " << zone.getOccupiedSpaces()
             << " | Offline: " << zone.getOfflineSpaces() << "\n";
        for (const ParkingSpace& space : zone.getSpaces()) {
            const char* sensorState = space.getSensorStatus() == SensorStatus::ACTIVE ? "ACTIVE" :
                                     (space.getSensorStatus() == SensorStatus::OFFLINE ? "OFFLINE" : "FAULTY");
            const char* spaceState = space.getStatus() == SpaceStatus::AVAILABLE ? "AVAILABLE" :
                                     (space.getStatus() == SpaceStatus::OCCUPIED ? "OCCUPIED" : "OUT_OF_SERVICE");
            cout << "  " << space.getSpaceId() << " | Sensor: " << space.getSensorId()
                 << " | Sensor state: " << sensorState
                 << " | Space state: " << spaceState << "\n";
        }
    }
    cout << "\nSensor states are updated automatically in the background every few seconds.\n";
}

// ------------------------------------------------------------------ menus

void AdministratorView::run(ParkingAdministrator& admin) {
    parkingAdmin = &admin;
    while (true) {
        ui::autosave();
        cout << "\n===== PARKING ADMINISTRATOR MENU =====\n"
             << "1. View Registered Users\n"
             << "2. Review Pending Vehicle Registrations\n"
             << "3. Review Pending Permit Applications\n"
             << "4. View All Permits\n"
             << "5. View All Violations\n"
             << "6. Review Recorded Violations (Confirm/Reject)\n"
             << "7. Manage Fines\n"
             << "8. Manage Complaints\n"
             << "9. Generate Monthly Report\n"
             << "S. Monitor Automatic Parking Sensors\n"
             << "0. Logout\n";
        string op = ui::readMenuChoice("Choose: ", "0123456789Ss");
        if (op == "1") viewUsers();
        else if (op == "2") reviewVehicles();
        else if (op == "3") reviewPermits();
        else if (op == "4") viewAllPermits();
        else if (op == "5") viewViolations();
        else if (op == "6") reviewViolations();
        else if (op == "7") manageFines();
        else if (op == "8") manageComplaints();
        else if (op == "9") generateReport();
        else if (op == "S" || op == "s") monitorParkingSensors();
        else if (op == "0") return;
        else cout << "Invalid option.\n";
    }
}

