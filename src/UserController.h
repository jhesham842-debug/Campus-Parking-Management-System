
#ifndef USERCONTROLLER_H
#define USERCONTROLLER_H

#include "UserManager.h"

class UserController {
private:
    UserManager& userManager;

public:
    UserController(UserManager& manager);

    bool registerUser(User* user);
    bool registerUser(unique_ptr<User> user);

    RegistrationResult registerAccount(const RegistrationData& data);

    vector<User*> getAllUsers() const;

    bool updateProfile(string userId, string phone,
                       string nationalId, string drivingLicense);

    // Empty text = the new phone / national ID are acceptable, otherwise the
    // message to show the person. A value that did not change is not re-checked.
    string checkProfile(const string& userId, const string& phone,
                        const string& nationalId, const string& drivingLicense = "") const;

    // Checks one registration field right after it is typed (format + duplicates).
    string fieldProblem(RegistrationField field, const string& value) const;

    bool loginUser(string email, string password);
    User* findUserByEmail(string email);
    User* findUserById(string id);
};

#endif

