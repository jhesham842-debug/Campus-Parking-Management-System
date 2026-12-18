#ifndef VEHICLE_H
#define VEHICLE_H

#include <iostream>
#include <string>
using namespace std;

#include "Enums.h"

class Vehicle {
private:
    string vehicleLicenseNumber;
    string plateNumber;
    string model;
    string color;
    string ownerId;
    string licenseExpiry;       // YYYY-MM-DD

    RegistrationStatus status;
    string rejectionReason;

public:
    Vehicle(string licenseNumber, string plate,
            string vehicleModel, string vehicleColor,
            string owner = "",
            string licenseExpiryDate = "");

    void updateVehicleInfo(string newModel,
                           string newColor);
    void updateLicenseExpiry(string newExpiryDate);

    string getVehicleDetails() const;

    void approve();

    void reject(string reason);

    string getPlateNumber() const;

    string getOwnerId() const;

    RegistrationStatus getStatus() const;

    string getRejectionReason() const;

    string getLicenseNumber() const;
    string getLicenseExpiry() const;
    string getModel() const;
    string getColor() const;
};

#endif
