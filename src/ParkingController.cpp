
#include "ParkingController.h"

// Constructor
ParkingController::ParkingController(ParkingManager& manager)
    : parkingManager(manager) {
}

// Add a new parking zone
void ParkingController::addZone(ParkingZone zone) {
    parkingManager.addZone(zone);
}

// Add a parking space to a zone
bool ParkingController::addParkingSpace(string zoneId, ParkingSpace space) {
    return parkingManager.addParkingSpace(zoneId, space);
}

// Find a parking zone
ParkingZone* ParkingController::findZone(string zoneId) {
    return parkingManager.findZone(zoneId);
}

// Get available spaces in a specific zone
int ParkingController::getAvailableSpaces(string zoneId) {
    return parkingManager.getAvailableSpaces(zoneId);
}

// Get total available spaces in all zones
int ParkingController::getTotalAvailableSpaces() {
    return parkingManager.getTotalAvailableSpaces();
}

// Update parking space status
bool ParkingController::updateSpaceStatus(
    string zoneId,
    string spaceId,
    SpaceStatus status) {

    return parkingManager.updateSpaceStatus(
        zoneId, spaceId, status);
}

vector<ParkingZone> ParkingController::getAllZones() const {
    return parkingManager.getAllZones();
}

ParkingZone* ParkingController::findZoneForCategory(UserCategory category) {
    return parkingManager.findZoneByCategory(category);
}

ZoneAvailability ParkingController::getAvailabilityFor(UserCategory category) {
    return parkingManager.getAvailabilityFor(category);
}

bool ParkingController::receiveSensorData(string zoneId, string spaceId,
                                          ParkingSensor& sensor, bool occupied) {
    return parkingManager.receiveSensorData(zoneId, spaceId, sensor, occupied);
}
