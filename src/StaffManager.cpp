#include "StaffManager.h"
#include <cctype>
#include "Validation.h"

static bool sixDigits(const string& code) {
    if (code.size() != 6) return false;
    for (char c : code) {
        if (!isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

StaffUser* StaffManager::findByEmail(const string& email) const {
    for (const auto& s : staff) {
        if (s->getEmail() == email) return s.get();
    }
    return nullptr;
}

StaffUser* StaffManager::findById(const string& id) const {
    for (const auto& s : staff) {
        if (s->getStaffId() == id) return s.get();
    }
    return nullptr;
}

StaffRegisterResult StaffManager::registerStaff(StaffRole role, const string& id,
                                                const string& name, const string& email,
                                                const string& password, const string& phone,
                                                const string& twoFactorCode) {
    if (validation::isBlank(id) || validation::isBlank(name) ||
        !validation::isValidEmail(email) || validation::isBlank(phone)) {
        return StaffRegisterResult::INVALID_DATA;
    }

    if (!validation::isValidFullName(name)) {
        return StaffRegisterResult::INVALID_NAME;
    }

    if (!validation::isValidPhone(phone)) {
        return StaffRegisterResult::INVALID_PHONE;
    }

    if (password.size() < MIN_PASSWORD_LENGTH || !validation::isStrongPassword(password)) {
        return StaffRegisterResult::WEAK_PASSWORD;
    }

    if (role != StaffRole::SECURITY && !sixDigits(twoFactorCode)) {
        return StaffRegisterResult::INVALID_2FA;
    }

    // Nothing may repeat: not with another staff account, not with any user.
    if (hasId(id)) return StaffRegisterResult::DUPLICATE_ID;
    if (hasEmail(email) || (emailUsedElsewhere && emailUsedElsewhere(email)))
        return StaffRegisterResult::DUPLICATE_EMAIL;
    if (hasName(name) || (nameUsedElsewhere && nameUsedElsewhere(name)))
        return StaffRegisterResult::DUPLICATE_NAME;
    if (hasPhone(phone) || (phoneUsedElsewhere && phoneUsedElsewhere(phone)))
        return StaffRegisterResult::DUPLICATE_PHONE;
    if (hasPassword(password) || (passwordUsedElsewhere && passwordUsedElsewhere(password)))
        return StaffRegisterResult::DUPLICATE_PASSWORD;

    unique_ptr<StaffUser> account;

    switch (role) {
        case StaffRole::PARKING_ADMIN:
            account.reset(new ParkingAdministrator(id, name, email, password, phone, twoFactorCode));
            break;
        case StaffRole::SECURITY:
            account.reset(new SecurityPersonnel(id, name, email, password, phone));
            break;
    }

    staff.push_back(std::move(account));
    return StaffRegisterResult::OK;
}

string StaffManager::fieldProblem(StaffField field, const string& value) const {
    switch (field) {
        case StaffField::ID:
            if (validation::isBlank(value)) return "Staff ID cannot be empty.";
            if (hasId(value)) return "This staff ID already exists.";
            return "";

        case StaffField::NAME:
            if (validation::isBlank(value)) return "Full name cannot be empty.";
            if (!validation::isValidFullName(value)) return validation::nameRule();
            if (hasName(value) || (nameUsedElsewhere && nameUsedElsewhere(value)))
                return validation::nameTakenRule();
            return "";

        case StaffField::EMAIL:
            if (validation::isBlank(value)) return "Email cannot be empty.";
            if (!validation::isValidEmail(value)) return validation::emailRule();
            if (hasEmail(value) || (emailUsedElsewhere && emailUsedElsewhere(value)))
                return validation::emailTakenRule();
            return "";

        case StaffField::PHONE:
            if (validation::isBlank(value)) return "Phone number cannot be empty.";
            if (!validation::isValidPhone(value)) return validation::phoneRule();
            if (hasPhone(value) || (phoneUsedElsewhere && phoneUsedElsewhere(value)))
                return validation::phoneTakenRule();
            return "";

        case StaffField::PASSWORD:
            if (validation::isBlank(value)) return "Password cannot be empty.";
            if (value.size() < MIN_PASSWORD_LENGTH || !validation::isStrongPassword(value))
                return validation::passwordRule();
            if (hasPassword(value) || (passwordUsedElsewhere && passwordUsedElsewhere(value)))
                return validation::passwordTakenRule();
            return "";

        case StaffField::TWO_FACTOR:
            return sixDigits(value) ? "" : "2FA code must contain exactly 6 digits.";
    }
    return "";
}

bool StaffManager::hasId(const string& id) const {
    return findById(id) != nullptr;
}

bool StaffManager::hasEmail(const string& email) const {
    for (const auto& s : staff) {
        if (validation::sameEmail(s->getEmail(), email)) return true;
    }
    return false;
}

bool StaffManager::hasPhone(const string& phone) const {
    if (phone.empty()) return false;
    for (const auto& s : staff) {
        if (s->getPhone() == phone) return true;
    }
    return false;
}

bool StaffManager::hasName(const string& name) const {
    for (const auto& s : staff) {
        if (validation::sameName(s->getName(), name)) return true;
    }
    return false;
}

bool StaffManager::hasPassword(const string& password) const {
    if (password.empty()) return false;
    for (const auto& s : staff) {
        if (s->getPasswordHash() == password) return true;
    }
    return false;
}

void StaffManager::setPhoneUsedElsewhere(function<bool(const string&)> check) {
    phoneUsedElsewhere = check;
}

void StaffManager::setNameUsedElsewhere(function<bool(const string&)> check) {
    nameUsedElsewhere = check;
}

void StaffManager::setPasswordUsedElsewhere(function<bool(const string&)> check) {
    passwordUsedElsewhere = check;
}

void StaffManager::setEmailUsedElsewhere(function<bool(const string&)> check) {
    emailUsedElsewhere = check;
}

bool StaffManager::restoreStaff(unique_ptr<StaffUser> account) {
    if (!account) return false;

    if (findById(account->getStaffId()) != nullptr ||
        findByEmail(account->getEmail()) != nullptr) {
        return false;
    }

    staff.push_back(std::move(account));
    return true;
}

template <typename T>
T* StaffManager::authenticate(const string& email, const string& password) {
    StaffUser* found = findByEmail(email);

    if (found == nullptr) return nullptr;

    T* typed = dynamic_cast<T*>(found);   // also checks the role
    if (typed == nullptr) return nullptr;

    return typed->login(email, password) ? typed : nullptr;
}

ParkingAdministrator* StaffManager::loginParkingAdministrator(const string& email, const string& password) {
    return authenticate<ParkingAdministrator>(email, password);
}


SecurityPersonnel* StaffManager::loginSecurityPersonnel(const string& email, const string& password) {
    return authenticate<SecurityPersonnel>(email, password);
}

vector<const StaffUser*> StaffManager::getAllStaff() const {
    vector<const StaffUser*> all;
    for (const auto& s : staff) all.push_back(s.get());
    return all;
}

size_t StaffManager::countByRole(StaffRole role) const {
    size_t count = 0;
    for (const auto& s : staff) {
        if (s->getRole() == role) count++;
    }
    return count;
}
