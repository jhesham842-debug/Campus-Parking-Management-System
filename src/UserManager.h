
#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include "User.h"
#include "RegistrationData.h"

using namespace std;

class UserManager {
private:
    vector<User*> users;
    vector<unique_ptr<User> > ownedUsers;

    // Asks "is this e-mail already used by another kind of account?"
    // (set in main.cpp, so UserManager does not need to know StaffManager).
    function<bool(const string&)> emailUsedElsewhere;

    // Asks "does a staff account (administrator / security) already use this
    // phone number / full name / password?" (set once by linkAccountManagers,
    // so UserManager does not need to know StaffManager).
    function<bool(const string&)> phoneUsedElsewhere;
    function<bool(const string&)> nameUsedElsewhere;
    function<bool(const string&)> passwordUsedElsewhere;

public:
    bool addUser(User* user);

    // Takes ownership of the user when registration succeeds.
    bool addUser(unique_ptr<User> user);

    // Validates the registration form, reports every problem found and, when
    // everything is fine, creates the account of the right kind.
    RegistrationResult registerAccount(const RegistrationData& data);

    vector<User*> getAllUsers() const;

    User* findUserById(string id);
    User* findUserByEmail(string email);

    bool loginUser(string email, string password);

    bool hasEmail(const string& email) const;
    void setEmailUsedElsewhere(function<bool(const string&)> check);

    // "exceptUserId" lets a person keep their own value when editing a profile.
    bool hasPhone(const string& phone, const string& exceptUserId = "") const;
    bool hasName(const string& name, const string& exceptUserId = "") const;
    bool hasPassword(const string& password) const;
    bool hasNationalId(const string& nationalId, const string& exceptUserId = "") const;
    bool hasUniversityId(const string& universityId, const string& exceptUserId = "") const;
    bool hasDrivingLicense(const string& license, const string& exceptUserId = "") const;

    void setPhoneUsedElsewhere(function<bool(const string&)> check);
    void setNameUsedElsewhere(function<bool(const string&)> check);
    void setPasswordUsedElsewhere(function<bool(const string&)> check);

    // THE one place where a registration field is checked (format AND
    // duplicates, against users and staff). Returns "" when the value is fine,
    // otherwise the message to show. The console asks it right after each
    // field is typed; registerAccount asks it again before creating the account.
    string fieldProblem(RegistrationField field, const string& value,
                        const string& exceptUserId = "") const;
};

#endif

