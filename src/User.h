#ifndef USER_H
#define USER_H

#include <iostream>
#include <string>
#include <vector>
#include "Enums.h"
using namespace std;

class User {
protected:
    string userId;
    string name;
    string email;
    string passwordHash;
    string phone;
    string nationalId;
    string drivingLicenseNumber;
    UserCategory userCategory;
    bool accountActive;

public:
    User(string id, string n, string e,
         string password, UserCategory category);

    virtual ~User() = default;

    virtual string getRole() const = 0;

    // Student ID / staff ID (empty for visitors).
    virtual string getUniversityId() const { return ""; }

    virtual bool registerUser();
    virtual bool login(string email, string pwd);
    virtual void updateProfile();
    void updateProfile(string newPhone, string newNationalId,
                       string newLicense);

    virtual int getMaxVehicles() const;

    string getUserId() const;
    string getName() const;
    string getEmail() const;
    UserCategory getCategory() const;
    string getPhone() const;
    string getPasswordHash() const;
    string getNationalId() const;
    string getDrivingLicense() const;
    bool isActive() const;

    void setPhone(string p);
    void setNationalId(string nid);
    void setDrivingLicense(string license);

    void setAccountStatus(bool active);
};

#endif
