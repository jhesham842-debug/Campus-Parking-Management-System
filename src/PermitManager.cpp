
#include "PermitManager.h"

// "Toyota Corolla (White)" - what the QR card shows about the car.
string vehicleDescription(const Vehicle& vehicle) {
    string text = vehicle.getModel();
    if (!vehicle.getColor().empty()) {
        text += (text.empty() ? "" : " ") + string("(") + vehicle.getColor() + ")";
    }
    return text;
}

// Add a new permit
bool PermitManager::addPermit(ParkingPermit* permit) {
    if (permit == nullptr) {
        return false;
    }

    if (permit->getPermitId() == "") {
        return false;
    }

    if (!permit->isApplicationSubmitted()) {
        return false;
    }

    if (findPermitById(permit->getPermitId()) != nullptr) {
        return false;
    }

    permits.push_back(permit);
    return true;
}

// Find permit using its ID
ParkingPermit* PermitManager::findPermitById(string id) {
    for (ParkingPermit* p : permits) {
        if (p->getPermitId() == id) {
            return p;
        }
    }

    return nullptr;
}

// Approve a pending permit
bool PermitManager::approvePermit(string id) {
    ParkingPermit* permit = findPermitById(id);

    if (permit == nullptr) {
        return false;
    }

    if (!permit->isApplicationSubmitted()) {
        return false;
    }

    if (permit->getStatus() != PermitStatus::PENDING) {
        return false;
    }

    permit->approve();
    return true;
}

// Reject a pending permit
bool PermitManager::rejectPermit(string id, string reason) {
    ParkingPermit* permit = findPermitById(id);

    if (permit == nullptr) {
        return false;
    }

    if (!permit->isApplicationSubmitted()) {
        return false;
    }

    if (permit->getStatus() != PermitStatus::PENDING) {
        return false;
    }

    if (reason == "") {
        return false;
    }

    permit->reject(reason);
    return true;
}

// Get permits with a specific status
vector<ParkingPermit*> PermitManager::getPermitsByStatus(PermitStatus status) {
    vector<ParkingPermit*> result;

    for (ParkingPermit* p : permits) {
        if (p->getStatus() == status) {
            result.push_back(p);
        }
    }

    return result;
}

// Get all permits
vector<ParkingPermit*> PermitManager::getAllPermits() {
    return permits;
}


PermitManager::PermitManager() : permitCounter(0) {}

bool PermitManager::hasActivePermitForPlate(const string& plate,
                                            time_t now) const {
    for (const ParkingPermit* p : permits) {
        if (p->getPlateNumber() != plate) {
            continue;
        }

        if (p->getStatus() == PermitStatus::PENDING ||
            (p->getStatus() == PermitStatus::APPROVED && p->isValid(now))) {
            return true;
        }
    }

    return false;
}

PermitApplyResult PermitManager::applyForRegularPermit(
    const User& owner, Vehicle& vehicle,
    const string& academicYear, string& newPermitId) {

    if (owner.getCategory() == UserCategory::VISITOR) {
        return PermitApplyResult::CATEGORY_NOT_ALLOWED;
    }

    if (academicYear.empty() || vehicle.getOwnerId() != owner.getUserId()) {
        return PermitApplyResult::INVALID_DATA;
    }

    if (vehicle.getStatus() != RegistrationStatus::APPROVED) {
        return PermitApplyResult::VEHICLE_NOT_APPROVED;
    }

    if (hasActivePermitForPlate(vehicle.getPlateNumber(), time(nullptr))) {
        return PermitApplyResult::ACTIVE_PERMIT_EXISTS;
    }

    unique_ptr<ParkingPermit> permit(
        new RegularPermit("P" + to_string(++permitCounter), academicYear));

    if (!permit->submitApplication(vehicle)) {
        return PermitApplyResult::VEHICLE_NOT_APPROVED;
    }
    permit->setHolderDetails(owner.getName(), vehicleDescription(vehicle));

    newPermitId = permit->getPermitId();
    permits.push_back(permit.get());
    ownedPermits.push_back(std::move(permit));
    return PermitApplyResult::OK;
}

PermitApplyResult PermitManager::applyForVisitorPermit(
    const User& owner, Vehicle& vehicle,
    time_t visitDate, string& newPermitId) {

    if (owner.getCategory() != UserCategory::VISITOR) {
        return PermitApplyResult::CATEGORY_NOT_ALLOWED;
    }

    if (vehicle.getOwnerId() != owner.getUserId()) {
        return PermitApplyResult::INVALID_DATA;
    }

    if (vehicle.getStatus() != RegistrationStatus::APPROVED) {
        return PermitApplyResult::VEHICLE_NOT_APPROVED;
    }

    if (hasActivePermitForPlate(vehicle.getPlateNumber(), time(nullptr))) {
        return PermitApplyResult::ACTIVE_PERMIT_EXISTS;
    }

    unique_ptr<ParkingPermit> permit(
        new VisitorPermit("VP" + to_string(++permitCounter), visitDate));

    if (!permit->submitApplication(vehicle)) {
        return PermitApplyResult::VEHICLE_NOT_APPROVED;
    }
    permit->setHolderDetails(owner.getName(), vehicleDescription(vehicle));

    newPermitId = permit->getPermitId();
    permits.push_back(permit.get());
    ownedPermits.push_back(std::move(permit));
    return PermitApplyResult::OK;
}

bool PermitManager::renewPermit(const string& id, const string& ownerId,
                                const string& nextYear) {
    ParkingPermit* permit = findPermitById(id);

    if (permit == nullptr || permit->getOwnerId() != ownerId ||
        nextYear.size() != 9 || nextYear[4] != '/' ||
        nextYear.substr(0, 4).find_first_not_of("0123456789") != string::npos ||
        nextYear.substr(5, 4).find_first_not_of("0123456789") != string::npos ||
        stoi(nextYear.substr(5, 4)) != stoi(nextYear.substr(0, 4)) + 1) {
        return false;
    }

    RegularPermit* regular = dynamic_cast<RegularPermit*>(permit);

    if (regular == nullptr) {
        return false;
    }

    time_t now = time(nullptr);
    const time_t renewalWindow = 30 * 24 * 60 * 60;
    bool eligible =
        permit->getStatus() == PermitStatus::EXPIRED ||
        (permit->getStatus() == PermitStatus::APPROVED &&
         permit->getExpiryDate() - now <= renewalWindow);

    if (!eligible) {
        return false;
    }

    regular->renew(nextYear);
    return true;
}

bool PermitManager::assignZone(const string& id, const string& zoneId) {
    ParkingPermit* permit = findPermitById(id);

    if (permit == nullptr || zoneId.empty()) {
        return false;
    }

    permit->assignZone(zoneId);
    return true;
}

vector<ParkingPermit*> PermitManager::getPermitsByOwner(const string& ownerId) const {
    vector<ParkingPermit*> result;

    for (ParkingPermit* p : permits) {
        if (p->getOwnerId() == ownerId) {
            result.push_back(p);
        }
    }

    return result;
}

bool PermitManager::restorePermit(unique_ptr<ParkingPermit> permit) {
    if (permit == nullptr || findPermitById(permit->getPermitId()) != nullptr) {
        return false;
    }

    permits.push_back(permit.get());
    ownedPermits.push_back(std::move(permit));
    return true;
}

int PermitManager::getPermitCounter() const {
    return permitCounter;
}

void PermitManager::setPermitCounter(int value) {
    permitCounter = value;
}

PermitApplyResult PermitManager::applyForRegularPermit(
    const User& owner, Vehicle* vehicle,
    const string& academicYear, string& newPermitId) {

    if (vehicle == nullptr) {
        return PermitApplyResult::NO_VEHICLE_SELECTED;
    }

    return applyForRegularPermit(owner, *vehicle, academicYear, newPermitId);
}

PermitApplyResult PermitManager::applyForVisitorPermit(
    const User& owner, Vehicle* vehicle,
    time_t visitDate, string& newPermitId) {

    if (vehicle == nullptr) {
        return PermitApplyResult::NO_VEHICLE_SELECTED;
    }

    return applyForVisitorPermit(owner, *vehicle, visitDate, newPermitId);
}

int PermitManager::upgradeLegacyQRCodes() {
    int upgraded = 0;
    for (ParkingPermit* permit : permits) {
        if (permit->upgradeQRCode()) {
            ++upgraded;
        }
    }
    return upgraded;
}
