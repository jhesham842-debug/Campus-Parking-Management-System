#ifndef STAFF_H
#define STAFF_H

#include <iostream>
#include <string>
#include "Enums.h"

using namespace std;

class User;
class Vehicle;
class ParkingPermit;
class VisitorPermit;
class Violation;
class Fine;
class Complaint;

enum class StaffRole { PARKING_ADMIN, SECURITY };

class StaffUser {
protected:
    string staffId;
    string name;
    string email;
    string passwordHash;
    string phone;

public:
    StaffUser(string id, string n, string e,
              string password, string p);

    virtual ~StaffUser() = default;

    bool login(string enteredEmail, string enteredPassword);

    // Abstract: every kind of staff account says which role it has.
    virtual StaffRole getRole() const = 0;

    // Read-only access (used by the storage layer and the views).
    string getStaffId() const { return staffId; }
    string getName() const { return name; }
    string getEmail() const { return email; }
    string getPasswordHash() const { return passwordHash; }
    string getPhone() const { return phone; }
};

// Administrator
class Administrator : public StaffUser {
protected:
    // Chosen by the administrator when the account is created.
    string twoFactorCode;

public:
    Administrator(string id, string n, string e,
                  string password, string p,
                  string twoFactor = "123456");

    bool verify2FA(string code);
    string getTwoFactorCode() const { return twoFactorCode; }
};

// Parking Administrator
class ParkingAdministrator : public Administrator {
public:
    ParkingAdministrator(string id, string n, string e,
                         string password, string p,
                         string twoFactor = "123456");

    StaffRole getRole() const override { return StaffRole::PARKING_ADMIN; }

    void reviewVehicle(Vehicle& v, bool approved, string reason);
    void reviewPermit(ParkingPermit& permit, bool approved, string reason);
    void reviewVisitorPermit(VisitorPermit& permit, bool approved);
    void reviewViolation(Violation& v, bool confirm);
    void updatePaymentStatus(Fine& f, PaymentStatus status);
    void reviewComplaint(Complaint& c);
    void updateComplaintStatus(Complaint& c, ComplaintStatus status);
};


#endif
