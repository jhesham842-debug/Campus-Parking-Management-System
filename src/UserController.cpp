
#include "UserController.h"
#include "Validation.h"

UserController::UserController(UserManager& manager)
    : userManager(manager) {
}

bool UserController::registerUser(User* user) {
    return userManager.addUser(user);
}

bool UserController::loginUser(string email, string password) {
    return userManager.loginUser(email, password);
}

User* UserController::findUserByEmail(string email) {
    return userManager.findUserByEmail(email);
}

User* UserController::findUserById(string id) {
    return userManager.findUserById(id);
}

bool UserController::registerUser(unique_ptr<User> user) {
    return userManager.addUser(std::move(user));
}

vector<User*> UserController::getAllUsers() const {
    return userManager.getAllUsers();
}

bool UserController::updateProfile(string userId, string phone,
                                   string nationalId, string drivingLicense) {
    User* user = userManager.findUserById(userId);

    if (user == nullptr) {
        return false;
    }

    if (!checkProfile(userId, phone, nationalId, drivingLicense).empty()) {
        return false;
    }

    user->updateProfile(phone, nationalId, drivingLicense);
    return true;
}

RegistrationResult UserController::registerAccount(const RegistrationData& data) {
    return userManager.registerAccount(data);
}

string UserController::checkProfile(const string& userId, const string& phone,
                                    const string& nationalId,
                                    const string& drivingLicense) const {
    User* user = userManager.findUserById(userId);
    if (user == nullptr) {
        return "User account not found.";
    }

    // A value that did not change is not checked again; a new value must be
    // valid AND must not belong to anybody else.
    if (!phone.empty() && phone != user->getPhone()) {
        string problem = userManager.fieldProblem(RegistrationField::PHONE, phone, userId);
        if (!problem.empty()) return problem;
    }

    if (!nationalId.empty() && nationalId != user->getNationalId()) {
        string problem = userManager.fieldProblem(RegistrationField::NATIONAL_ID, nationalId, userId);
        if (!problem.empty()) return problem;
    }

    if (!drivingLicense.empty() && drivingLicense != user->getDrivingLicense() &&
        userManager.hasDrivingLicense(drivingLicense, userId)) {
        return validation::drivingLicenseTakenRule();
    }

    return "";
}

string UserController::fieldProblem(RegistrationField field, const string& value) const {
    return userManager.fieldProblem(field, value);
}
