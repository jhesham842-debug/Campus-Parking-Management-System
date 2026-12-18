#ifndef SECURITYVIEW_H
#define SECURITYVIEW_H

#include <string>
#include "SecurityController.h"
#include "ViolationController.h"
#include "ParkingController.h"
#include "UserController.h"
#include "VehicleController.h"

class SecurityView {
private:
    SecurityController& security;
    ViolationController& violations;
    ParkingController& parking;
    UserController& users;
    VehicleController& vehicles;

    void scanQR();
    void viewPermitInformation();
    void lookUpOwnerByPlate();
    void recordViolation();
    void parkingStatus();

    void printPermit(const ParkingPermit& permit) const;
    void printOwner(const std::string& userId);
    void submitViolation(const std::string& plate, ViolationType type,
                         const std::string& description);

public:
    SecurityView(SecurityController& s, ViolationController& v,
                 ParkingController& p, UserController& u,
                 VehicleController& veh);
    void run(SecurityPersonnel& officer);   // officer = the account that logged in
};

#endif
