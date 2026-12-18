
#include "Staff.h"
#include "Vehicle.h"
#include "Permit.h"
#include "Violation.h"
#include "Fine.h"
#include "Complaint.h"



StaffUser::StaffUser(string id, string n, string e,
                     string password, string p) {
    staffId = id;
    name = n;
    email = e;
    passwordHash = password;
    phone = p;
}

bool StaffUser::login(string enteredEmail, string enteredPassword) {
    if (email == enteredEmail && passwordHash == enteredPassword) {
        return true;
    }

    return false;
}



Administrator::Administrator(string id, string n, string e,
                             string password, string p,
                             string twoFactor)
    : StaffUser(id, n, e, password, p), twoFactorCode(twoFactor) {
}

bool Administrator::verify2FA(string code) {
    return !twoFactorCode.empty() && code == twoFactorCode;
}



ParkingAdministrator::ParkingAdministrator(string id, string n,
                                             string e, string password,
                                             string p, string twoFactor)
    : Administrator(id, n, e, password, p, twoFactor) {
}

void ParkingAdministrator::reviewVehicle(Vehicle& v, bool approved,
                                          string reason) {
    if (approved) {
        v.approve();
    }
    else {
        v.reject(reason);
    }
}

void ParkingAdministrator::reviewPermit(ParkingPermit& permit,
                                        bool approved, string reason) {
    if (approved) {
        permit.approve();
    }
    else {
        permit.reject(reason);
    }
}

void ParkingAdministrator::reviewVisitorPermit(VisitorPermit& permit,
                                               bool approved) {
    if (approved) {
        permit.approve();
    }
    else {
        permit.reject("Visitor permit rejected");
    }
}

void ParkingAdministrator::reviewViolation(Violation& v, bool confirm) {
    v.reviewViolation(confirm);
}

void ParkingAdministrator::updatePaymentStatus(Fine& f,PaymentStatus status) {
    f.updatePaymentStatus(status);
}

void ParkingAdministrator::reviewComplaint(Complaint& c) {
    c.updateStatus(ComplaintStatus::IN_REVIEW);
}

void ParkingAdministrator::updateComplaintStatus(Complaint& c,ComplaintStatus status) {
    c.updateStatus(status);
}


