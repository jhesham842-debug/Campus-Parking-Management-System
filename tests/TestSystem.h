#ifndef TESTSYSTEM_H
#define TESTSYSTEM_H

#include <string>
#include "JsonStorage.h"
#include "UserTypes.h"
#include "AccessVerificationSystem.h"
#include "AccountLinks.h"

// A complete, empty system wired like main.cpp (without any console view).
// Every test builds its own, so tests never depend on each other.
struct TestSystem {
    UserManager users;
    StaffManager staff;
    VehicleManager vehicles;
    PermitManager permits;
    ParkingManager parking;
    ComplaintManager complaints;
    ParkingPolicy policy;
    ViolationManager violations;
    AccessVerificationSystem access;
    JsonStorage storage;

    explicit TestSystem(const std::string& file = "test_data.json")
        : violations(policy, vehicles),
          access(permits),
          storage(file, users, staff, vehicles, permits, violations,
                  complaints, parking) {
        linkAccountManagers(users, staff);

        parking.addZone(ParkingZone("Z-STUDENT", "Student Zone", UserCategory::STUDENT));
        parking.addParkingSpace("Z-STUDENT", ParkingSpace("ST-01"));
        parking.addParkingSpace("Z-STUDENT", ParkingSpace("ST-02"));
    }
};

#endif
