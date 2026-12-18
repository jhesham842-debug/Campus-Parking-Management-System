
#include "User.h"

User::User(string id, string n, string e, string password,
           UserCategory category) {

    userId = id;
    name = n;
    email = e;
    passwordHash = password;
    phone = "";
    nationalId = "";
    drivingLicenseNumber = "";
    userCategory = category;

    accountActive = true;
}

bool User::registerUser() {
    if (name.empty() || email.empty() ||
        passwordHash.empty()) {
        return false;
    }

    return true;
}

bool User::login(string enteredEmail, string enteredPassword) {
    if (accountActive &&
        email == enteredEmail &&
        passwordHash == enteredPassword) {
        return true;
    }

    return false;
}
void User::updateProfile() {
    cout << "Profile updated successfully.\n";
}

int User::getMaxVehicles() const {
    return 2;
}

string User::getUserId() const {
    return userId;
}

string User::getName() const {
    return name;
}

string User::getEmail() const {
    return email;
}

UserCategory User::getCategory() const {
    return userCategory;
}

void User::setPhone(string p) {
    phone = p;
}

void User::setNationalId(string nid) {
    nationalId = nid;
}

void User::setDrivingLicense(string license) {
    drivingLicenseNumber = license;
}

void User::setAccountStatus(bool active) {
    accountActive = active;
}

void User::updateProfile(string newPhone, string newNationalId,
                         string newLicense) {
    phone = newPhone;
    nationalId = newNationalId;
    drivingLicenseNumber = newLicense;
}

string User::getPhone() const { return phone; }
string User::getNationalId() const { return nationalId; }
string User::getDrivingLicense() const { return drivingLicenseNumber; }
bool User::isActive() const { return accountActive; }

string User::getPasswordHash() const {
    return passwordHash;
}
