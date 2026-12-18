#ifndef ADMINISTRATORVIEW_H
#define ADMINISTRATORVIEW_H

#include <string>
#include "VehicleController.h"
#include "PermitController.h"
#include "ViolationController.h"
#include "ComplaintController.h"
#include "UserController.h"
#include "ParkingController.h"
#include "Staff.h"

class AdministratorView {
private:
    VehicleController& vehicles;
    PermitController& permits;
    ViolationController& violations;
    ComplaintController& complaints;
    UserController& users;
    ParkingController& parking;
    // The Parking Administrator who is logged in right now.
    ParkingAdministrator* parkingAdmin;

    // Parking administrator actions
    void viewUsers();
    void reviewVehicles();
    void reviewPermits();
    void viewAllPermits();
    void viewViolations();
    void reviewViolations();
    void manageFines();
    void manageComplaints();
    void generateReport();
    void monitorParkingSensors();

    std::string zoneNameFor(const ParkingPermit& permit) const;
    std::string ownerLabel(const std::string& userId) const;
    static void printViolation(const Violation& v);

public:
    AdministratorView(VehicleController& v, PermitController& p,
                      ViolationController& vio, ComplaintController& c,
                      UserController& u, ParkingController& park);

    void run(ParkingAdministrator& admin);            // Parking administrator menu
};

#endif
