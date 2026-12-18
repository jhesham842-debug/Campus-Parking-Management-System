
#include "VehicleController.h"

VehicleController::VehicleController(VehicleManager& manager)
    : vehicleManager(manager) {
}

RegisterResult VehicleController::registerVehicle(
    const User& owner,
    string licenseNumber,
    string plate,
    string model,
    string color,
    string licenseExpiry) {

    return vehicleManager.registerVehicle(
        owner, licenseNumber, plate, model, color, licenseExpiry);
}

Vehicle* VehicleController::findVehicleByPlate(string plate) {
    return vehicleManager.findByPlate(plate);
}

bool VehicleController::licenseExists(string licenseNumber) const {
    return vehicleManager.licenseExists(licenseNumber);
}

vector<Vehicle> VehicleController::getVehiclesByOwner(string ownerId) {
    return vehicleManager.getVehiclesByOwner(ownerId);
}

vector<Vehicle> VehicleController::getVehiclesByStatus(RegistrationStatus status) {
    return vehicleManager.getVehiclesByStatus(status);
}

bool VehicleController::updateVehicleLicenseExpiry(string plate, string ownerId,
                                                    string newExpiryDate) {
    return vehicleManager.updateVehicleLicenseExpiry(plate, ownerId, newExpiryDate);
}

vector<string> VehicleController::findMissingFields(string licenseNumber,
                                                    string plate, string model,
                                                    string color) {
    return VehicleManager::findMissingFields(licenseNumber, plate, model, color);
}
