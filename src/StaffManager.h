#ifndef STAFFMANAGER_H
#define STAFFMANAGER_H

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Staff.h"
#include "SecurityPersonnel.h"

using namespace std;

enum class StaffRegisterResult {
    OK,
    INVALID_DATA,       // empty field or bad e-mail format
    INVALID_NAME,       // not 3 to 5 names of Arabic/English letters
    INVALID_PHONE,      // not an Egyptian mobile number (11 digits, 010/011/012/015)
    WEAK_PASSWORD,      // breaks the password rules (length, upper, lower, digit, symbol)
    INVALID_2FA,        // administrators only: the code must be 6 digits
    DUPLICATE_ID,
    DUPLICATE_EMAIL,
    DUPLICATE_NAME,     // another user/staff account already has this full name
    DUPLICATE_PHONE,    // another user/staff account already has this phone number
    DUPLICATE_PASSWORD  // another user/staff account already uses this password
};

// The fields that are checked one by one while the person is typing.
enum class StaffField { ID, NAME, EMAIL, PHONE, PASSWORD, TWO_FACTOR };

// Owns every staff account (Parking Administrator and Security Personnel).
// Nothing is hard-coded: the accounts exist only because
// somebody registered them (or because they were loaded from storage).
class StaffManager {
private:
    vector<unique_ptr<StaffUser> > staff;

    template <typename T>
    T* authenticate(const string& email, const string& password);

    // "Is this e-mail already used by a user account?" (set in main.cpp)
    function<bool(const string&)> emailUsedElsewhere;

    // "Does a user account already use this phone number / name / password?"
    // (set once by linkAccountManagers)
    function<bool(const string&)> phoneUsedElsewhere;
    function<bool(const string&)> nameUsedElsewhere;
    function<bool(const string&)> passwordUsedElsewhere;

    StaffUser* findByEmail(const string& email) const;
    StaffUser* findById(const string& id) const;

public:
    static const size_t MIN_PASSWORD_LENGTH = 6;

    // Staff create their own account. twoFactorCode is only used for the two
    // Parking Administrator (ignored for security personnel).
    StaffRegisterResult registerStaff(StaffRole role, const string& id,
                                      const string& name, const string& email,
                                      const string& password, const string& phone,
                                      const string& twoFactorCode);

    // Used by the storage layer: no validation of the password rules, only
    // duplicate checks. Takes ownership.
    bool restoreStaff(unique_ptr<StaffUser> account);

    // Login: return the account if the e-mail/password match AND the account
    // has the requested role, otherwise nullptr.
    ParkingAdministrator* loginParkingAdministrator(const string& email, const string& password);
    SecurityPersonnel*    loginSecurityPersonnel(const string& email, const string& password);

    // Staff-side lookups (the other side is asked through the hooks below).
    bool hasId(const string& id) const;
    bool hasEmail(const string& email) const;
    bool hasPhone(const string& phone) const;
    bool hasName(const string& name) const;
    bool hasPassword(const string& password) const;

    void setEmailUsedElsewhere(function<bool(const string&)> check);
    void setPhoneUsedElsewhere(function<bool(const string&)> check);
    void setNameUsedElsewhere(function<bool(const string&)> check);
    void setPasswordUsedElsewhere(function<bool(const string&)> check);

    // THE one place where a staff registration field is checked (format AND
    // duplicates, against staff and users). "" = fine, otherwise the message
    // to show. The console asks it right after each field is typed;
    // registerStaff asks the same rules again before creating the account.
    string fieldProblem(StaffField field, const string& value) const;

    vector<const StaffUser*> getAllStaff() const;
    size_t countByRole(StaffRole role) const;
};

#endif
