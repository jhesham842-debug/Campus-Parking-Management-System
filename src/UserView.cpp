#include "UserView.h"
#include "ViewHelpers.h"
#include "Messages.h"
#include "Validation.h"
#include <iostream>
#include <memory>
#include <filesystem>
#include <cstdlib>
#include <cmath>
#include <algorithm>

using namespace std;

UserView::UserView(UserController& u, VehicleController& v,
                   PermitController& p, ParkingController& park,
                   ComplaintController& c, ViolationController& vio)
    : users(u), vehicles(v), permits(p), parking(park),
      complaints(c), violations(vio), currentUser(nullptr) {}

string UserView::zoneNameFor(const ParkingPermit& permit) const {
    if (permit.getZoneId().empty()) return "";
    ParkingZone* zone = parking.findZone(permit.getZoneId());
    return zone ? zone->getZoneName() : permit.getZoneId();
}

// ---------------------------------------------------------------- account

void UserView::registerUser() {
    cout << "\n--- Register User ---\n1. Student\n2. University Staff\n3. Visitor\n";
    string type = ui::readMenuChoice("Account type: ", "123");

    RegistrationData data;
    data.category = (type == "1") ? UserCategory::STUDENT
                  : (type == "2") ? UserCategory::STAFF
                                  : UserCategory::VISITOR;

    // Every field is checked as soon as Enter is pressed (format AND duplicates
    // against users and staff). Only the wrong field is asked again, so the
    // person continues from where they stopped.
    auto ask = [this](const string& prompt, RegistrationField field) {
        return ui::readValidated(prompt, [this, field](const string& v) {
            return users.fieldProblem(field, v);
        });
    };

    data.userId = ask("User ID: ", RegistrationField::USER_ID);
    data.name = ask("Full name (3 to 5 names): ", RegistrationField::NAME);
    data.nationalId = ask("National ID (14 digits): ", RegistrationField::NATIONAL_ID);
    if (data.category == UserCategory::STUDENT) {
        data.universityId = ask("University ID (student ID): ", RegistrationField::UNIVERSITY_ID);
    } else if (data.category == UserCategory::STAFF) {
        data.universityId = ask("University ID (staff ID): ", RegistrationField::UNIVERSITY_ID);
        data.department = ui::readValidated("Department: ", [](const string& v) {
            return ui::requiredText(v, "Department");
        });
    }
    data.email = ask("Email: ", RegistrationField::EMAIL);
    data.phone = ask("Phone number (11 digits, e.g. 01012345678): ", RegistrationField::PHONE);
    data.password = ask("Password (6+ chars, upper, lower, digit, symbol): ", RegistrationField::PASSWORD);
    if (data.category == UserCategory::VISITOR) {
        data.visitPurpose = ui::readValidated("Visit purpose: ", [](const string& v) {
            return ui::requiredText(v, "Visit purpose");
        });
        data.organization = ui::readValidated("Organization: ", [](const string& v) {
            return ui::requiredText(v, "Organization");
        });
    }

    RegistrationResult result = users.registerAccount(data);

    if (result.success) {
        for (const string& message : result.messages) cout << message << "\n";
    } else {
        cout << "Registration failed:\n";
        for (const string& message : result.messages) cout << " - " << message << "\n";
    }
}

void UserView::login() {
    string email = ui::readValidated("Email: ", [](const string& v) {
        return validation::isValidEmail(v) ? string() : validation::emailRule();
    });
    string password = ui::readValidated("Password: ", [](const string& v) {
        return validation::isBlank(v) ? string("Password cannot be empty.") : string();
    });

    if (!users.loginUser(email, password)) {
        User* known = users.findUserByEmail(email);
        if (known && !known->isActive()) {
            cout << "Your account is suspended. Please contact the administrator.\n";
        } else {
            cout << "Invalid email or password.\n";
        }
        return;
    }

    currentUser = users.findUserByEmail(email);
    if (!currentUser) {
        cout << "User account not found.\n";
        return;
    }

    cout << "\nWelcome, " << currentUser->getName() << "!\n";
    dashboard();
    currentUser = nullptr;
}

void UserView::viewDetails() const {
    cout << "\nUser ID: " << currentUser->getUserId()
         << "\nName: " << currentUser->getName()
         << "\nEmail: " << currentUser->getEmail()
         << "\nRole: " << currentUser->getRole()
         << "\nCategory: " << ui::toString(currentUser->getCategory())
         << "\nPhone: " << (currentUser->getPhone().empty() ? "-" : currentUser->getPhone())
         << "\nNational ID: " << (currentUser->getNationalId().empty() ? "-" : currentUser->getNationalId())
         << "\nDriving license: " << (currentUser->getDrivingLicense().empty() ? "-" : currentUser->getDrivingLicense())
         << "\n";
}

void UserView::updateProfile() {
    cout << "\n--- Update Profile (press Enter to keep the current value) ---\n";
    string phone = ui::readValidated("Phone [" + currentUser->getPhone() + "]: ", [this](const string& v) {
        if (v.empty()) return string();
        if (!validation::isValidPhone(v)) return validation::phoneRule();
        return users.checkProfile(currentUser->getUserId(), v, currentUser->getNationalId());
    });
    string nid = ui::readValidated("National ID [" + currentUser->getNationalId() + "]: ", [this](const string& v) {
        if (v.empty()) return string();
        if (!validation::isValidNationalId(v)) return validation::nationalIdRule();
        return users.checkProfile(currentUser->getUserId(), currentUser->getPhone(), v);
    });
    string license = ui::readValidated("Driving license number [" + currentUser->getDrivingLicense() + "]: ", [this](const string& v) {
        if (v.empty()) return string();
        return users.checkProfile(currentUser->getUserId(), currentUser->getPhone(),
                                  currentUser->getNationalId(), v);
    });

    if (phone.empty()) phone = currentUser->getPhone();
    if (nid.empty()) nid = currentUser->getNationalId();
    if (license.empty()) license = currentUser->getDrivingLicense();

    string problem = users.checkProfile(currentUser->getUserId(), phone, nid, license);
    if (problem.empty() &&
        users.updateProfile(currentUser->getUserId(), phone, nid, license)) {
        cout << "Profile updated successfully.\n";
    } else {
        cout << "Update failed. " << problem << "\n";
    }
}

// --------------------------------------------------------------- vehicles

void UserView::registerVehicle() {
    string license = ui::readValidated("Vehicle license number: ", [this](const string& v) {
        string problem = ui::requiredText(v, "Vehicle license number");
        if (!problem.empty()) return problem;
        if (vehicles.licenseExists(v)) return validation::vehicleLicenseTakenRule();
        return string();
    });
    string plate = ui::readValidated("Plate number (e.g. ABC 123): ", [this](const string& v) {
        if (!validation::isValidPlate(v)) return validation::plateRule();
        if (vehicles.findVehicleByPlate(v)) return string("This plate number is already registered.");
        return string();
    });
    string model = ui::readValidated("Vehicle model: ", [](const string& v) {
        return ui::requiredText(v, "Vehicle model");
    });
    string color = ui::readValidated("Vehicle color: ", [](const string& v) {
        return ui::requiredText(v, "Vehicle color");
    });
    string expiry = ui::readValidated("License expiry date (YYYY-MM-DD): ", [](const string& v) {
        return validation::isValidFutureDate(v) ? string() : validation::licenseExpiryRule();
    });

    RegisterResult result = vehicles.registerVehicle(
        *currentUser, license, plate, model, color, expiry);

    vector<string> missing;
    if (result == RegisterResult::INVALID_DATA) {
        missing = vehicles.findMissingFields(license, plate, model, color);
    }

    cout << feedback::vehicleRegistration(result, currentUser->getMaxVehicles(),
                                          missing) << "\n";
}

void UserView::viewVehicles() {
    vector<Vehicle> list = vehicles.getVehiclesByOwner(currentUser->getUserId());
    if (list.empty()) {
        cout << "No vehicles registered.\n";
        return;
    }
    for (const Vehicle& v : list) {
        cout << "\n" << v.getVehicleDetails()
             << "\nRegistration status: " << ui::toString(v.getStatus()) << "\n";
        if (v.getStatus() == RegistrationStatus::REJECTED) {
            cout << "Rejection reason: " << v.getRejectionReason() << "\n";
        }
    }
}

void UserView::updateVehicle() {
    // Let the user select one of their own vehicles; the only updated field
    // they enter is the new vehicle-license expiry date.
    vector<Vehicle> list = vehicles.getVehiclesByOwner(currentUser->getUserId());
    if (list.empty()) {
        cout << "You have no registered vehicles to update.\n";
        return;
    }

    cout << "\n--- Update Vehicle License Expiry ---\n";
    for (size_t i = 0; i < list.size(); ++i) {
        cout << (i + 1) << ". " << list[i].getPlateNumber()
             << " | " << list[i].getModel()
             << " | Current license expiry: "
             << (list[i].getLicenseExpiry().empty() ? "-" : list[i].getLicenseExpiry())
             << "\n";
    }

    string selected = ui::readOneOf("Select vehicle: ", [&]() {
        vector<string> options;
        for (size_t i = 0; i < list.size(); ++i) options.push_back(to_string(i + 1));
        return options;
    }());

    const string& plate = list[static_cast<size_t>(stoi(selected) - 1)].getPlateNumber();
    string expiry = ui::readValidated(
        "New vehicle license expiry date (YYYY-MM-DD): ",
        [](const string& value) {
            return validation::isValidFutureDate(value)
                ? string() : validation::licenseExpiryRule();
        });

    if (vehicles.updateVehicleLicenseExpiry(plate, currentUser->getUserId(), expiry)) {
        cout << "Vehicle license expiry date updated successfully.\n";
        ui::autosave();
    } else {
        cout << "Update failed. Make sure the selected vehicle belongs to your account "
                "and the new expiry date is valid.\n";
    }
}

// ---------------------------------------------------------------- permits

void UserView::applyForPermit() {
    string plate = ui::readValidated("Plate of your approved vehicle (Enter = none): ", [this](const string& v) {
        if (v.empty()) return string();
        Vehicle* found = vehicles.findVehicleByPlate(v);
        if (!found || found->getOwnerId() != currentUser->getUserId()) return string("Vehicle not found under your account.");
        if (found->getStatus() != RegistrationStatus::APPROVED) return string("Vehicle must be approved before applying.");
        return string();
    });

    Vehicle* vehicle = plate.empty() ? nullptr : vehicles.findVehicleByPlate(plate);

    string newId;
    PermitApplyResult result;
    if (currentUser->getCategory() == UserCategory::VISITOR) {
        result = permits.applyForVisitorPermit(*currentUser, vehicle,
                                               time(nullptr), newId);
    } else {
        string year = vehicle ? ui::readValidated("Academic year (e.g. 2026/2027): ", [](const string& v) {
            return v.size() == 9 && v[4] == '/' && v.substr(0,4).find_first_not_of("0123456789") == string::npos && v.substr(5).find_first_not_of("0123456789") == string::npos
                ? string() : "Enter the academic year in YYYY/YYYY format.";
        }) : "";
        result = permits.applyForRegularPermit(*currentUser, vehicle, year, newId);
    }

    cout << feedback::permitApplication(result, newId) << "\n";
}

void UserView::viewPermits() {
    vector<ParkingPermit*> list = permits.getPermitsByOwner(currentUser->getUserId());
    if (list.empty()) {
        cout << "No permits found.\n";
        return;
    }

    time_t now = time(nullptr);
    for (const ParkingPermit* p : list) {
        cout << "\n" << ui::permitSummary(*p, zoneNameFor(*p), now) << "\n";

        if (p->getStatus() == PermitStatus::APPROVED && p->isValid(now)) {
            cout << "\n========== YOUR PARKING QR CODE ==========\n"
                 << "Show this QR code to Security. Security will scan it.\n"
                 << "Permit ID: " << p->getPermitId() << "\n";

            // Reprint the QR in the logged-in user's console and refresh the image.
            int result = p->renderQRImage(true);
            if (result != 0) {
                cout << "Could not print the QR in the console. QR image location: "
                     << p->getQRCodeImagePath() << "\n";
            }
            cout << "\nQR text (any phone camera can read it):\n" << p->getQRCode() << "\n";
            cout << "==========================================\n";
        } else if (p->getStatus() == PermitStatus::PENDING) {
            cout << "Your permit is waiting for administrator approval.\n";
        } else if (p->getStatus() == PermitStatus::REJECTED) {
            cout << "This permit was rejected and has no active QR code.\n";
        } else if (p->getStatus() == PermitStatus::APPROVED) {
            cout << "This permit has expired. Please renew it before using it.\n";
        }
    }
}

void UserView::renewPermit() {
    vector<ParkingPermit*> list = permits.getPermitsByOwner(currentUser->getUserId());
    time_t now = time(nullptr);
    vector<RegularPermit*> regulars;
    cout << "\n--- Your Regular Permits ---\n";
    for (ParkingPermit* p : list) {
        RegularPermit* regular = dynamic_cast<RegularPermit*>(p);
        if (!regular) continue;
        regulars.push_back(regular);
        long long remaining = p->getExpiryDate() == 0 ? 0 :
            static_cast<long long>(ceil(difftime(p->getExpiryDate(), now) / 86400.0));
        cout << "\nPermit ID: " << p->getPermitId()
             << "\nPermit Type: REGULAR"
             << "\nPermit Status: " << ui::permitStatusText(*p, now)
             << "\nVehicle Plate Number: " << p->getPlateNumber()
             << "\nParking Zone: " << zoneNameFor(*p)
             << "\nIssue Date: " << ui::formatDate(p->getIssueDate())
             << "\nCurrent Expiry Date: " << ui::formatDate(p->getExpiryDate())
             << "\nRemaining Days: " << (p->getExpiryDate() == 0 ? "N/A" :
                    (remaining <= 0 ? "0 (expired)" : to_string(remaining)))
             << "\n";
    }
    if (regulars.empty()) {
        cout << "You have no regular permits to renew.\n";
        return;
    }

    string id = ui::readValidated("\nEnter Permit ID to renew (Enter to cancel): ", [this](const string& value) {
        if (value.empty()) return string();
        for (ParkingPermit* p : permits.getPermitsByOwner(currentUser->getUserId()))
            if (p->getPermitId() == value && dynamic_cast<RegularPermit*>(p)) return string();
        return string("Permit ID not found among your Regular permits.");
    });
    if (id.empty()) return;

    ParkingPermit* permit = permits.findPermitById(id);
    if (!permit || permit->getOwnerId() != currentUser->getUserId()) {
        cout << "This permit does not belong to your account.\n";
        return;
    }
    long long remaining = static_cast<long long>(ceil(difftime(permit->getExpiryDate(), now) / 86400.0));
    if (permit->getStatus() == PermitStatus::PENDING) {
        cout << "This permit already has a pending application.\n";
        return;
    }
    if (permit->getStatus() == PermitStatus::REJECTED) {
        cout << "A rejected permit cannot be renewed.\n";
        return;
    }
    bool expired = ui::permitStatusText(*permit, now) == "EXPIRED" || permit->getStatus() == PermitStatus::EXPIRED;
    bool eligible = expired || (permit->getStatus() == PermitStatus::APPROVED && remaining <= 30);
    if (!eligible) {
        time_t eligibleAt = permit->getExpiryDate() - (30 * 24 * 60 * 60);
        cout << "Renewal is not available yet. Your permit has " << remaining
             << " days remaining. You can renew starting " << ui::formatDate(eligibleAt)
             << " (30 days before expiry).\n";
        return;
    }
    cout << "\nRenew this permit?\n" << ui::permitSummary(*permit, zoneNameFor(*permit), now) << "\n";
    string confirm = ui::readMenuChoice("1. Confirm renewal  0. Cancel: ", "10");
    if (confirm != "1") return;

    string year = ui::readValidated("Next academic year (YYYY/YYYY): ", [](const string& value) {
        if (value.size() != 9 || value[4] != '/' ||
            value.substr(0,4).find_first_not_of("0123456789") != string::npos ||
            value.substr(5).find_first_not_of("0123456789") != string::npos)
            return string("Enter the academic year in YYYY/YYYY format.");
        int first = stoi(value.substr(0,4)), second = stoi(value.substr(5,4));
        return second == first + 1 ? string() : string("The second year must be exactly one year after the first.");
    });

    if (permits.renewPermit(id, currentUser->getUserId(), year)) {
        ui::autosave();
        cout << "Renewal request submitted successfully. Waiting for Parking Administrator approval.\n";
    } else {
        cout << "Renewal request could not be submitted. Please check the permit status and eligibility.\n";
    }
}

// ------------------------------------------------------- fines/complaints

void UserView::viewFines() {
    vector<Fine> list = violations.getFinesByUser(currentUser->getUserId());
    if (list.empty()) {
        cout << "No fines found.\n";
        return;
    }
    double unpaid = 0;
    for (const Fine& f : list) {
        cout << "\n" << f.getFineDetails()
             << "\nPayment status: " << ui::toString(f.getPaymentStatus()) << "\n";
        if (f.getPaymentStatus() == PaymentStatus::UNPAID) unpaid += f.getAmount();
    }
    cout << "\nTotal unpaid: " << unpaid << "\n";
}

void UserView::submitComplaint() {
    string subject = ui::readValidated("Subject: ", [](const string& v) {
        return v.size() >= 5 && !validation::isBlank(v) ? string() : "Subject must contain at least 5 characters.";
    });
    string desc = ui::readValidated("Description: ", [](const string& v) {
        return v.size() >= 10 && !validation::isBlank(v) ? string() : "Description must contain at least 10 characters.";
    });
    string id = complaints.submitComplaint(currentUser->getUserId(), subject, desc);
    if (id.empty()) cout << "Could not submit the complaint.\n";
    else cout << "Complaint submitted. Your complaint ID is " << id << "\n";
}

void UserView::viewComplaints() {
    vector<Complaint> list = complaints.getComplaintsByUser(currentUser->getUserId());
    if (list.empty()) {
        cout << "No complaints submitted.\n";
        return;
    }
    for (const Complaint& c : list) {
        cout << "\n" << c.getComplaintDetails()
             << "\nStatus: " << ui::toString(c.getStatus()) << "\n";
    }
}

// ---------------------------------------------------------------- parking

void UserView::parkingMenu() {
    ZoneAvailability info = parking.getAvailabilityFor(currentUser->getCategory());

    cout << "\n--- Parking Availability (All Zones) ---\n"
         << "SIMULATED SENSOR DATA - NOT REAL HARDWARE\n";
    const vector<ParkingZone> zones = parking.getAllZones();
    for (const ParkingZone& zone : zones) {
        cout << "\n" << zone.getZoneName() << " (" << zone.getZoneId() << ")"
             << "\nTotal spaces: " << zone.getTotalSpaces()
             << "\nAvailable: " << zone.getAvailableSpaces()
             << "\nOccupied: " << zone.getOccupiedSpaces()
             << "\nOffline: " << zone.getOfflineSpaces() << "\n";
    }
    if (info.zoneFound && info.full) {
        cout << "NOTICE: " << info.notification << "\n";
    }
    cout << "Total available spaces on campus: "
         << parking.getTotalAvailableSpaces() << "\n";
}

// -------------------------------------------------------------- navigation

void UserView::dashboard() {
    while (true) {
        ui::autosave();
        cout << "\n========== USER DASHBOARD ==========\n"
             << " 1. View My Details\n"
             << " 2. Update Profile\n"
             << " 3. Register Vehicle\n"
             << " 4. View My Vehicles\n"
             << " 5. Update Vehicle Info\n"
             << " 6. Apply for Parking Permit\n"
             << " 7. View My Permits\n"
             << " 8. Renew Permit\n"
             << " 9. View My Fines\n"
             << "10. Submit Complaint\n"
             << "11. View My Complaints\n"
             << "12. Parking Availability\n"
             << " 0. Logout\n";
        string op = ui::readOneOf("Choose: ", {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12"});
        if (op == "1") viewDetails();
        else if (op == "2") updateProfile();
        else if (op == "3") registerVehicle();
        else if (op == "4") viewVehicles();
        else if (op == "5") updateVehicle();
        else if (op == "6") applyForPermit();
        else if (op == "7") viewPermits();
        else if (op == "8") renewPermit();
        else if (op == "9") viewFines();
        else if (op == "10") submitComplaint();
        else if (op == "11") viewComplaints();
        else if (op == "12") parkingMenu();
        else if (op == "0") return;
        else cout << "Invalid option.\n";
    }
}

void UserView::run() {
    while (true) {
        ui::autosave();
        cout << "\n========== USER MENU ==========\n"
             << "1. Register\n2. Login\n0. Back\n";
        string choice = ui::readOneOf("Choose: ", {"0", "1", "2"});
        if (choice == "1") registerUser();
        else if (choice == "2") login();
        else if (choice == "0") return;
        else cout << "Invalid option.\n";
    }
}
