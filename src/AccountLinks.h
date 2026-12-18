#ifndef ACCOUNTLINKS_H
#define ACCOUNTLINKS_H

#include <string>
#include "UserManager.h"
#include "StaffManager.h"

// One person = one account. The user side and the staff side each keep their
// own list, so each manager is told how to ask the other one. After this call
// the full name, phone number, e-mail and password can never repeat between
// ANY two accounts (student, staff member, visitor, administrator, security).
// main.cpp and the automated tests both call it, so they behave the same.
inline void linkAccountManagers(UserManager& users, StaffManager& staff) {
    users.setEmailUsedElsewhere([&staff](const std::string& v) { return staff.hasEmail(v); });
    users.setPhoneUsedElsewhere([&staff](const std::string& v) { return staff.hasPhone(v); });
    users.setNameUsedElsewhere([&staff](const std::string& v) { return staff.hasName(v); });
    users.setPasswordUsedElsewhere([&staff](const std::string& v) { return staff.hasPassword(v); });

    staff.setEmailUsedElsewhere([&users](const std::string& v) { return users.hasEmail(v); });
    staff.setPhoneUsedElsewhere([&users](const std::string& v) { return users.hasPhone(v); });
    staff.setNameUsedElsewhere([&users](const std::string& v) { return users.hasName(v); });
    staff.setPasswordUsedElsewhere([&users](const std::string& v) { return users.hasPassword(v); });
}

#endif
