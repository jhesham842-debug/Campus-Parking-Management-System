
#ifndef USER_TYPES_H
#define USER_TYPES_H

#include "User.h"

class Student : public User {
private:
    string studentId;

public:
    Student(string id, string n, string e,
            string password, string sid)
        : User(id, n, e, password, UserCategory::STUDENT) {
        studentId = sid;
    }

    string getStudentId() const {
        return studentId;
    }

    string getUniversityId() const override {
        return studentId;
    }

    string getRole() const override {
        return "Student";
    }
};


class UniversityStaff : public User {
private:
    string staffId;
    string department;

public:
    UniversityStaff(string id, string n, string e,
                    string password, string sid,
                    string dept)
        : User(id, n, e, password, UserCategory::STAFF) {
        staffId = sid;
        department = dept;
    }

    string getStaffId() const {
        return staffId;
    }

    string getUniversityId() const override {
        return staffId;
    }

    string getDepartment() const {
        return department;
    }

    string getRole() const override {
        return "University Staff";
    }
};


class Visitor : public User {
private:
    string visitPurpose;
    string organization;

public:
    Visitor(string id, string n, string e,
            string password, string purpose,
            string org)
        : User(id, n, e, password, UserCategory::VISITOR) {
        visitPurpose = purpose;
        organization = org;
    }

    string getVisitPurpose() const {
        return visitPurpose;
    }

    string getOrganization() const {
        return organization;
    }

    string getRole() const override {
        return "Visitor";
    }
};

#endif

