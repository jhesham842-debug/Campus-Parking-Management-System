#include "VehicleManager.h"
#include "Validation.h"

int VehicleManager::countByOwner(string ownerId) const {
    int count = 0;

    for (const Vehicle& v : vehicles) {
        if (v.getOwnerId() == ownerId) {
            count++;
        }
    }

    return count;
}

bool VehicleManager::plateExists(string plate) const {
    string wanted = validation::normalizePlate(plate);

    for (const Vehicle& v : vehicles) {
        if (validation::normalizePlate(v.getPlateNumber()) == wanted) {
            return true;
        }
    }

    return false;
}

bool VehicleManager::licenseExists(string licenseNumber) const {
    string wanted = validation::normalizeCode(licenseNumber);
    if (wanted.empty()) return false;

    for (const Vehicle& v : vehicles) {
        if (validation::normalizeCode(v.getLicenseNumber()) == wanted) {
            return true;
        }
    }

    return false;
}

RegisterResult VehicleManager::registerVehicle(const User& owner, string licenseNumber,
                                               string plate, string model,
                                               string color, string licenseExpiry) {
    if (countByOwner(owner.getUserId()) >= owner.getMaxVehicles()) {
        return RegisterResult::LIMIT_REACHED;
    }

    if (!findMissingFields(licenseNumber, plate, model, color).empty()) {
        return RegisterResult::INVALID_DATA;
    }

    if (!validation::isValidPlate(plate)) {
        return RegisterResult::INVALID_PLATE;
    }

    if (!validation::isValidFutureDate(licenseExpiry)) {
        return RegisterResult::INVALID_EXPIRY;
    }

    if (plateExists(plate)) {
        return RegisterResult::DUPLICATE_PLATE;
    }

    if (licenseExists(licenseNumber)) {
        return RegisterResult::DUPLICATE_LICENSE;
    }

    vehicles.push_back(Vehicle(licenseNumber, plate, model, color,
                               owner.getUserId(), licenseExpiry));
    return RegisterResult::OK;
}

Vehicle* VehicleManager::findByPlate(string plate) {
    string wanted = validation::normalizePlate(plate);

    for (Vehicle& v : vehicles) {
        if (validation::normalizePlate(v.getPlateNumber()) == wanted) {
            return &v;
        }
    }

    return nullptr;
}

string VehicleManager::findOwnerByPlate(string plate) const {
    string wanted = validation::normalizePlate(plate);

    for (const Vehicle& v : vehicles) {
        if (validation::normalizePlate(v.getPlateNumber()) == wanted) {
            return v.getOwnerId();
        }
    }

    return "";
}

vector<Vehicle> VehicleManager::getVehiclesByOwner(string ownerId) const {
    vector<Vehicle> result;

    for (const Vehicle& v : vehicles) {
        if (v.getOwnerId() == ownerId) {
            result.push_back(v);
        }
    }

    return result;
}

vector<Vehicle> VehicleManager::getVehiclesByStatus(RegistrationStatus status) const {
    vector<Vehicle> result;

    for (const Vehicle& v : vehicles) {
        if (v.getStatus() == status) {
            result.push_back(v);
        }
    }

    return result;
}

bool VehicleManager::updateVehicleLicenseExpiry(string plate, string ownerId,
                                                string newExpiryDate) {
    // Only the owner may update the vehicle, and the new license date must
    // be a real calendar date strictly later than today.
    if (!validation::isValidFutureDate(newExpiryDate)) {
        return false;
    }

    Vehicle* v = findByPlate(plate);
    if (v == nullptr || v->getOwnerId() != ownerId) {
        return false;
    }

    // Preserve the plate, license number, model, color, owner and review status.
    v->updateLicenseExpiry(newExpiryDate);
    return true;
}

vector<Vehicle> VehicleManager::getAllVehicles() const {
    return vector<Vehicle>(vehicles.begin(), vehicles.end());
}

bool VehicleManager::restoreVehicle(const Vehicle& vehicle) {
    if (plateExists(vehicle.getPlateNumber())) {
        return false;
    }

    vehicles.push_back(vehicle);
    return true;
}

vector<string> VehicleManager::findMissingFields(const string& licenseNumber,
                                                 const string& plate,
                                                 const string& model,
                                                 const string& color) {
    vector<string> missing;

    if (licenseNumber.empty()) missing.push_back("Vehicle license number");
    if (plate.empty())         missing.push_back("Plate number");
    if (model.empty())         missing.push_back("Vehicle model");
    if (color.empty())         missing.push_back("Vehicle color");

    return missing;
}
