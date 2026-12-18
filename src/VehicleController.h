#ifndef VEHICLECONTROLLER_H
#define VEHICLECONTROLLER_H

#include "VehicleManager.h"

class VehicleController {
private:
    VehicleManager& vehicleManager;

public:
    VehicleController(VehicleManager& manager);

    RegisterResult registerVehicle(const User& owner,
                                   string licenseNumber,
                                   string plate,
                                   string model,
                                   string color,
                                   string licenseExpiry);

    vector<string> findMissingFields(string licenseNumber, string plate,
                                     string model, string color);

    Vehicle* findVehicleByPlate(string plate);

    bool licenseExists(string licenseNumber) const;

    vector<Vehicle> getVehiclesByOwner(string ownerId);

    vector<Vehicle> getVehiclesByStatus(RegistrationStatus status);

    bool updateVehicleLicenseExpiry(string plate, string ownerId,
                                    string newExpiryDate);
};

#endif
