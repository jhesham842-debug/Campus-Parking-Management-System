
#include "PermitController.h"

// Constructor
PermitController::PermitController(PermitManager& manager)
    : permitManager(manager) {
}

// Submit a new permit
bool PermitController::submitPermit(ParkingPermit* permit) {
    return permitManager.addPermit(permit);
}

// Approve a permit
bool PermitController::approvePermit(string id) {
    return permitManager.approvePermit(id);
}

// Reject a permit
bool PermitController::rejectPermit(string id, string reason) {
    return permitManager.rejectPermit(id, reason);
}

// Find permit by ID
ParkingPermit* PermitController::findPermitById(string id) {
    return permitManager.findPermitById(id);
}

// Get permits by status
vector<ParkingPermit*> PermitController::getPermitsByStatus(PermitStatus status) {
    return permitManager.getPermitsByStatus(status);
}

// Get all permits
vector<ParkingPermit*> PermitController::getAllPermits() {
    return permitManager.getAllPermits();
}


PermitApplyResult PermitController::applyForRegularPermit(
    const User& owner, Vehicle& vehicle,
    string academicYear, string& newPermitId) {
    return permitManager.applyForRegularPermit(owner, vehicle,
                                               academicYear, newPermitId);
}

PermitApplyResult PermitController::applyForVisitorPermit(
    const User& owner, Vehicle& vehicle,
    time_t visitDate, string& newPermitId) {
    return permitManager.applyForVisitorPermit(owner, vehicle,
                                               visitDate, newPermitId);
}

bool PermitController::renewPermit(string id, string ownerId, string nextYear) {
    return permitManager.renewPermit(id, ownerId, nextYear);
}

bool PermitController::assignZone(string id, string zoneId) {
    return permitManager.assignZone(id, zoneId);
}

vector<ParkingPermit*> PermitController::getPermitsByOwner(string ownerId) {
    return permitManager.getPermitsByOwner(ownerId);
}

PermitApplyResult PermitController::applyForRegularPermit(
    const User& owner, Vehicle* vehicle,
    string academicYear, string& newPermitId) {
    return permitManager.applyForRegularPermit(owner, vehicle,
                                               academicYear, newPermitId);
}

PermitApplyResult PermitController::applyForVisitorPermit(
    const User& owner, Vehicle* vehicle,
    time_t visitDate, string& newPermitId) {
    return permitManager.applyForVisitorPermit(owner, vehicle,
                                               visitDate, newPermitId);
}
