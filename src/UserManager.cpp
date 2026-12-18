
#include "UserManager.h"
#include <cctype>
#include "UserTypes.h"
#include "Validation.h"

bool UserManager::addUser(User* user) {

    if (user == nullptr) {
        return false;
    }

    if (user->getUserId().empty() ||
        user->getName().empty() ||
        user->getEmail().empty()) {
        return false;
    }

    if (user->getName().find_first_not_of(" \t") == string::npos) {
        return false;
    }

    if (!validation::isValidEmail(user->getEmail())) {
        return false;
    }

    if (findUserById(user->getUserId()) != nullptr ||
        hasEmail(user->getEmail())) {
        return false;
    }

    if (emailUsedElsewhere && emailUsedElsewhere(user->getEmail())) {
        return false;
    }

    users.push_back(user);
    return true;
}

bool UserManager::hasEmail(const string& email) const {
    for (const User* u : users) {
        if (validation::sameEmail(u->getEmail(), email)) return true;
    }
    return false;
}

bool UserManager::hasPhone(const string& phone, const string& exceptUserId) const {
    if (phone.empty()) return false;
    for (const User* u : users) {
        if (u->getUserId() != exceptUserId && u->getPhone() == phone) return true;
    }
    return false;
}

bool UserManager::hasName(const string& name, const string& exceptUserId) const {
    for (const User* u : users) {
        if (u->getUserId() != exceptUserId && validation::sameName(u->getName(), name)) return true;
    }
    return false;
}

bool UserManager::hasPassword(const string& password) const {
    if (password.empty()) return false;
    for (const User* u : users) {
        if (u->getPasswordHash() == password) return true;
    }
    return false;
}

bool UserManager::hasNationalId(const string& nationalId, const string& exceptUserId) const {
    if (nationalId.empty()) return false;
    for (const User* u : users) {
        if (u->getUserId() != exceptUserId && u->getNationalId() == nationalId) return true;
    }
    return false;
}

bool UserManager::hasUniversityId(const string& universityId, const string& exceptUserId) const {
    string wanted = validation::normalizeCode(universityId);
    if (wanted.empty()) return false;
    for (const User* u : users) {
        if (u->getUserId() != exceptUserId &&
            validation::normalizeCode(u->getUniversityId()) == wanted) return true;
    }
    return false;
}

bool UserManager::hasDrivingLicense(const string& license, const string& exceptUserId) const {
    string wanted = validation::normalizeCode(license);
    if (wanted.empty()) return false;
    for (const User* u : users) {
        if (u->getUserId() != exceptUserId &&
            validation::normalizeCode(u->getDrivingLicense()) == wanted) return true;
    }
    return false;
}

void UserManager::setPhoneUsedElsewhere(function<bool(const string&)> check) {
    phoneUsedElsewhere = check;
}

void UserManager::setNameUsedElsewhere(function<bool(const string&)> check) {
    nameUsedElsewhere = check;
}

void UserManager::setPasswordUsedElsewhere(function<bool(const string&)> check) {
    passwordUsedElsewhere = check;
}

string UserManager::fieldProblem(RegistrationField field, const string& value,
                                 const string& exceptUserId) const {
    switch (field) {
        case RegistrationField::USER_ID:
            if (validation::isBlank(value)) return "User ID cannot be empty.";
            for (const User* u : users) {
                if (u->getUserId() == value) return "This User ID is already taken.";
            }
            return "";

        case RegistrationField::NAME:
            if (validation::isBlank(value)) return "Full name cannot be empty.";
            if (!validation::isValidFullName(value)) return validation::nameRule();
            if (hasName(value, exceptUserId) || (nameUsedElsewhere && nameUsedElsewhere(value)))
                return validation::nameTakenRule();
            return "";

        case RegistrationField::NATIONAL_ID:
            if (validation::isBlank(value)) return "National ID cannot be empty.";
            if (!validation::isValidNationalId(value)) return validation::nationalIdRule();
            if (hasNationalId(value, exceptUserId)) return validation::nationalIdTakenRule();
            return "";

        case RegistrationField::UNIVERSITY_ID:
            if (validation::isBlank(value)) return "University ID cannot be empty.";
            if (hasUniversityId(value, exceptUserId)) return validation::universityIdTakenRule();
            return "";

        case RegistrationField::EMAIL:
            if (validation::isBlank(value)) return "Email cannot be empty.";
            if (!validation::isValidEmail(value)) return validation::emailRule();
            if (hasEmail(value) || (emailUsedElsewhere && emailUsedElsewhere(value)))
                return validation::emailTakenRule();
            return "";

        case RegistrationField::PHONE:
            if (validation::isBlank(value)) return "Phone number cannot be empty.";
            if (!validation::isValidPhone(value)) return validation::phoneRule();
            if (hasPhone(value, exceptUserId) || (phoneUsedElsewhere && phoneUsedElsewhere(value)))
                return validation::phoneTakenRule();
            return "";

        case RegistrationField::PASSWORD:
            if (validation::isBlank(value)) return "Password cannot be empty.";
            if (!validation::isStrongPassword(value)) return validation::passwordRule();
            if (hasPassword(value) || (passwordUsedElsewhere && passwordUsedElsewhere(value)))
                return validation::passwordTakenRule();
            return "";
    }
    return "";
}

void UserManager::setEmailUsedElsewhere(function<bool(const string&)> check) {
    emailUsedElsewhere = check;
}

User* UserManager::findUserById(string id) {
    for (User* u : users) {
        if (u->getUserId() == id) {
            return u;
        }
    }

    return nullptr;
}

User* UserManager::findUserByEmail(string email) {
    for (User* u : users) {
        if (u->getEmail() == email) {
            return u;
        }
    }

    return nullptr;
}

bool UserManager::loginUser(string email, string password) {
    User* user = findUserByEmail(email);

    if (user == nullptr) {
        return false;
    }

    return user->login(email, password);
}

bool UserManager::addUser(unique_ptr<User> user) {
    if (!addUser(user.get())) {
        return false;
    }

    ownedUsers.push_back(std::move(user));
    return true;
}

vector<User*> UserManager::getAllUsers() const {
    return users;
}

RegistrationResult UserManager::registerAccount(const RegistrationData& data) {
    RegistrationResult result;

    // 1. Required fields (a visitor has no university ID).
    struct Required { const string& value; const char* label; };
    vector<Required> required = {
        {data.userId, "User ID"},
        {data.name, "Full name"},
    };
    if (data.category != UserCategory::VISITOR) {
        required.push_back({data.universityId, "University ID"});
    }
    required.push_back({data.nationalId, "National ID"});
    required.push_back({data.email, "Email"});
    required.push_back({data.phone, "Phone number"});
    required.push_back({data.password, "Password"});

    for (const Required& field : required) {
        if (validation::isBlank(field.value)) {
            result.missingFields.push_back(field.label);
            result.messages.push_back(string(field.label) + " is required.");
        }
    }

    // 2. Format and uniqueness (users AND staff), only for the fields that
    //    were filled in. Same rules the console applies while typing.
    auto check = [&](RegistrationField field, const string& value) {
        if (validation::isBlank(value)) return;
        string problem = fieldProblem(field, value);
        if (!problem.empty()) result.messages.push_back(problem);
    };
    check(RegistrationField::EMAIL, data.email);
    check(RegistrationField::NAME, data.name);
    check(RegistrationField::NATIONAL_ID, data.nationalId);
    check(RegistrationField::PHONE, data.phone);
    check(RegistrationField::PASSWORD, data.password);
    check(RegistrationField::USER_ID, data.userId);
    if (data.category != UserCategory::VISITOR) {
        check(RegistrationField::UNIVERSITY_ID, data.universityId);
    }

    if (!result.messages.empty()) {
        return result;     // nothing is created when anything is wrong
    }

    // 3. Create the account of the right kind and store the phone number.
    unique_ptr<User> user;
    switch (data.category) {
        case UserCategory::STUDENT:
            user.reset(new Student(data.userId, data.name, data.email,
                                   data.password, data.universityId));
            break;
        case UserCategory::STAFF:
            user.reset(new UniversityStaff(data.userId, data.name, data.email,
                                           data.password, data.universityId,
                                           data.department));
            break;
        case UserCategory::VISITOR:
            user.reset(new Visitor(data.userId, data.name, data.email,
                                   data.password, data.visitPurpose,
                                   data.organization));
            break;
    }
    user->setPhone(data.phone);
    user->setNationalId(data.nationalId);

    if (!addUser(std::move(user))) {
        result.messages.push_back("Registration could not be completed.");
        return result;
    }

    result.success = true;
    result.messages.push_back("Registration completed successfully. You can now log in.");
    return result;
}
