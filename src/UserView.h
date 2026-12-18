#ifndef USERVIEW_H
#define USERVIEW_H

#include <string>
#include "UserController.h"
#include "VehicleController.h"
#include "PermitController.h"
#include "ParkingController.h"
#include "ComplaintController.h"
#include "ViolationController.h"
#include "UserTypes.h"

class UserView {
private:
    UserController& users;
    VehicleController& vehicles;
    PermitController& permits;
    ParkingController& parking;
    ComplaintController& complaints;
    ViolationController& violations;

    User* currentUser;

    void registerUser();
    void login();
    void dashboard();

    void viewDetails() const;
    void updateProfile();
    void registerVehicle();
    void viewVehicles();
    void updateVehicle();
    void applyForPermit();
    void viewPermits();
    void renewPermit();
    void viewFines();
    void submitComplaint();
    void viewComplaints();
    void parkingMenu();

    std::string zoneNameFor(const ParkingPermit& permit) const;

public:
    UserView(UserController& u, VehicleController& v,
             PermitController& p, ParkingController& park,
             ComplaintController& c, ViolationController& vio);
    void run();
};

#endif
