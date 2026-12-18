#include "Vehicle.h"

Vehicle::Vehicle(string licenseNumber, string plate,
                 string vehicleModel, string vehicleColor,
                 string owner, string licenseExpiryDate) {

    vehicleLicenseNumber = licenseNumber;
    plateNumber = plate;
    model = vehicleModel;
    color = vehicleColor;
    ownerId = owner;
    licenseExpiry = licenseExpiryDate;

    status = RegistrationStatus::PENDING;
    rejectionReason = "";
}

void Vehicle::updateVehicleInfo(string newModel,
                                string newColor) {
    model = newModel;
    color = newColor;
}

void Vehicle::updateLicenseExpiry(string newExpiryDate) {
    licenseExpiry = newExpiryDate;
}

string Vehicle::getVehicleDetails() const {
    return "Plate: " + plateNumber +
           "\nModel: " + model +
           "\nColor: " + color +
           (licenseExpiry.empty() ? "" : "\nLicense expiry: " + licenseExpiry);
}

void Vehicle::approve() {
    status = RegistrationStatus::APPROVED;
    rejectionReason = "";
}

void Vehicle::reject(string reason) {
    status = RegistrationStatus::REJECTED;
    rejectionReason = reason;
}

string Vehicle::getPlateNumber() const {
    return plateNumber;
}

RegistrationStatus Vehicle::getStatus() const {
    return status;
}

string Vehicle::getRejectionReason() const {
    return rejectionReason;
}

string Vehicle::getOwnerId() const {
    return ownerId;
}

string Vehicle::getLicenseNumber() const {
    return vehicleLicenseNumber;
}

string Vehicle::getModel() const {
    return model;
}

string Vehicle::getColor() const {
    return color;
}

string Vehicle::getLicenseExpiry() const {
    return licenseExpiry;
}
