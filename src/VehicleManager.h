
#ifndef VEHICLEMANAGER_H
#define VEHICLEMANAGER_H

#include <string>
#include <list>
#include <vector>
#include "User.h"
#include "Vehicle.h"

using namespace std;

class VehicleManager {
private:
    list<Vehicle> vehicles;

    int countByOwner(string ownerId) const;
    bool plateExists(string plate) const;

public:
    // True when a vehicle with this license number is already registered
    // (spaces, hyphens and letter case are ignored).
    bool licenseExists(string licenseNumber) const;

    RegisterResult registerVehicle(const User& owner,
                                   string licenseNumber,
                                   string plate,
                                   string model,
                                   string color,
                                   string licenseExpiry);

    // Labels of the required fields that are empty (e.g. "Plate number").
    static vector<string> findMissingFields(const string& licenseNumber,
                                            const string& plate,
                                            const string& model,
                                            const string& color);

    Vehicle* findByPlate(string plate);

    string findOwnerByPlate(string plate) const;

    vector<Vehicle> getVehiclesByOwner(string ownerId) const;

    vector<Vehicle> getVehiclesByStatus(RegistrationStatus status) const;

    bool updateVehicleLicenseExpiry(string plate, string ownerId,
                                    string newExpiryDate);

    // Used by the storage layer.
    vector<Vehicle> getAllVehicles() const;
    bool restoreVehicle(const Vehicle& vehicle);
};

#endif

