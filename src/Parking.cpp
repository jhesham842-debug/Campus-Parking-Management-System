#include "Parking.h"
#include <utility>

ParkingSpace::ParkingSpace(string id) {
    spaceId = id;
    sensorId = "SEN-" + id;
    availabilityStatus = SpaceStatus::AVAILABLE;
    sensorStatus = SensorStatus::ACTIVE;
    lastUpdated = time(nullptr);
}

ParkingSpace::ParkingSpace(const ParkingSpace& other) {
    std::lock_guard<std::mutex> lock(other.stateMutex);
    spaceId = other.spaceId; sensorId = other.sensorId;
    availabilityStatus = other.availabilityStatus;
    sensorStatus = other.sensorStatus; lastUpdated = other.lastUpdated;
}

ParkingSpace& ParkingSpace::operator=(const ParkingSpace& other) {
    if (this == &other) return *this;
    std::unique_lock<std::mutex> a(stateMutex, std::defer_lock);
    std::unique_lock<std::mutex> b(other.stateMutex, std::defer_lock);
    std::lock(a, b);
    spaceId = other.spaceId; sensorId = other.sensorId;
    availabilityStatus = other.availabilityStatus;
    sensorStatus = other.sensorStatus; lastUpdated = other.lastUpdated;
    return *this;
}

void ParkingSpace::updateAvailability(SpaceStatus status) {
    std::lock_guard<std::mutex> lock(stateMutex);
    availabilityStatus = status;
    if (status != SpaceStatus::OUT_OF_SERVICE) sensorStatus = SensorStatus::ACTIVE;
    lastUpdated = time(nullptr);
}

bool ParkingSpace::checkAvailability() const {
    std::lock_guard<std::mutex> lock(stateMutex);
    return sensorStatus == SensorStatus::ACTIVE && availabilityStatus == SpaceStatus::AVAILABLE;
}

string ParkingSpace::getSpaceId() const { return spaceId; }
SpaceStatus ParkingSpace::getStatus() const {
    std::lock_guard<std::mutex> lock(stateMutex); return availabilityStatus;
}
string ParkingSpace::getSensorId() const {
    std::lock_guard<std::mutex> lock(stateMutex); return sensorId;
}
SensorStatus ParkingSpace::getSensorStatus() const {
    std::lock_guard<std::mutex> lock(stateMutex); return sensorStatus;
}
time_t ParkingSpace::getLastUpdated() const {
    std::lock_guard<std::mutex> lock(stateMutex); return lastUpdated;
}
void ParkingSpace::applySimulatedReading(bool occupied) {
    std::lock_guard<std::mutex> lock(stateMutex);
    if (sensorStatus != SensorStatus::ACTIVE) return;
    availabilityStatus = occupied ? SpaceStatus::OCCUPIED : SpaceStatus::AVAILABLE;
    lastUpdated = time(nullptr);
}
void ParkingSpace::setSensorStatus(SensorStatus status) {
    std::lock_guard<std::mutex> lock(stateMutex);
    sensorStatus = status;
    availabilityStatus = status == SensorStatus::ACTIVE ? SpaceStatus::AVAILABLE : SpaceStatus::OUT_OF_SERVICE;
    lastUpdated = time(nullptr);
}
void ParkingSpace::restorePersistedState(SpaceStatus space, SensorStatus sensor, time_t updated) {
    std::lock_guard<std::mutex> lock(stateMutex);
    sensorStatus = sensor;
    availabilityStatus = sensor == SensorStatus::ACTIVE ? space : SpaceStatus::OUT_OF_SERVICE;
    lastUpdated = updated > 0 ? updated : time(nullptr);
}

// ================= ParkingZone =================

ParkingZone::ParkingZone(string id, string name, UserCategory category) {
    zoneId = id;
    zoneName = name;
    allowedCategory = category;
}

void ParkingZone::addSpace(ParkingSpace space) {
    spaces.push_back(space);
}

int ParkingZone::getAvailableSpaces() const {
    int count = 0;

    for (size_t i = 0; i < spaces.size(); i++) {
        if (spaces[i].checkAvailability()) {
            count++;
        }
    }

    return count;
}

string ParkingZone::getZoneName() const {
    return zoneName;
}

string ParkingZone::getZoneId() const {
    return zoneId;
}

UserCategory ParkingZone::getAllowedCategory() const {
    return allowedCategory;
}
bool ParkingZone::updateSpaceStatus(string spaceId, SpaceStatus status) {
    for (ParkingSpace& space : spaces) {
        if (space.getSpaceId() == spaceId) {
            space.updateAvailability(status);
            return true;
        }
    }

    return false;
}

int ParkingZone::getTotalSpaces() const {
    return static_cast<int>(spaces.size());
}

int ParkingZone::getOccupiedSpaces() const {
    int occupied = 0;
    for (const ParkingSpace& space : spaces) {
        if (space.getSensorStatus() == SensorStatus::ACTIVE && space.getStatus() == SpaceStatus::OCCUPIED) ++occupied;
    }
    return occupied;
}
int ParkingZone::getOfflineSpaces() const {
    int offline = 0;
    for (const ParkingSpace& space : spaces)
        if (space.getSensorStatus() != SensorStatus::ACTIVE) ++offline;
    return offline;
}

ParkingSensor::ParkingSensor(string id) {
    sensorId = id;
    sensorStatus = SensorStatus::ACTIVE;
    lastUpdate = time(nullptr);
}

bool ParkingSensor::detectOccupancy() const {
    return sensorStatus == SensorStatus::ACTIVE;
}

void ParkingSensor::sendOccupancyData(ParkingSpace& space, bool occupied) {
    if (sensorStatus == SensorStatus::ACTIVE) {

        if (occupied) {
            space.updateAvailability(SpaceStatus::OCCUPIED);
        }
        else {
            space.updateAvailability(SpaceStatus::AVAILABLE);
        }

        lastUpdate = time(nullptr);
    }
}

SensorStatus ParkingSensor::getSensorStatus() const {
    return sensorStatus;
}

const vector<ParkingSpace>& ParkingZone::getSpaces() const { return spaces; }
vector<ParkingSpace>& ParkingZone::getSpaces() { return spaces; }

ParkingSpace* ParkingZone::findSpace(string spaceId) {
    for (ParkingSpace& space : spaces) {
        if (space.getSpaceId() == spaceId) {
            return &space;
        }
    }

    return nullptr;
}
