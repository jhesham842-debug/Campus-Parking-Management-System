#ifndef REGISTRATIONDATA_H
#define REGISTRATIONDATA_H

#include <string>
#include <vector>
#include "Enums.h"

// The fields that are checked one by one while the person is typing.
enum class RegistrationField {
    USER_ID,
    NAME,
    NATIONAL_ID,
    UNIVERSITY_ID,
    EMAIL,
    PHONE,
    PASSWORD
};

// Everything a person types on the registration form (FR-01).
struct RegistrationData {
    UserCategory category = UserCategory::STUDENT;

    std::string userId;
    std::string name;
    std::string nationalId;     // Egyptian national ID (14 digits)
    std::string email;
    std::string phone;
    std::string password;

    std::string universityId;   // student ID or staff ID (not used by visitors)
    std::string department;     // university staff only
    std::string visitPurpose;   // visitors only
    std::string organization;   // visitors only
};

// What the registration form should tell the person.
struct RegistrationResult {
    bool success = false;

    // Labels of required fields that were left empty (e.g. "Email").
    std::vector<std::string> missingFields;

    // Messages to display: a confirmation on success, otherwise one
    // validation message per problem found.
    std::vector<std::string> messages;
};

#endif
