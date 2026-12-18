
#include "ParkingManager.h"
#include <chrono>
#include <random>

ParkingManager::~ParkingManager() { stopAutomaticSimulation(); }

void ParkingManager::startAutomaticSimulation() {
    bool expected = false;
    if (simulationRunning.compare_exchange_strong(expected, true))
        simulationThread = std::thread(&ParkingManager::simulationLoop, this);
}

void ParkingManager::stopAutomaticSimulation() {
    simulationRunning = false;
    if (simulationThread.joinable()) simulationThread.join();
}

void ParkingManager::simulationLoop() {
    std::mt19937 rng(static_cast<unsigned int>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    std::uniform_real_distribution<double> chance(0.0, 1.0);
    // Non-blocking background simulation: one short update every six seconds.
    while (simulationRunning.load()) {
        // Sleep in short slices so shutdown never waits for a full simulation cycle.
        for (int slice = 0; slice < 60 && simulationRunning.load(); ++slice)
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        if (!simulationRunning.load()) break;
        for (ParkingZone& zone : zones) {
            for (ParkingSpace& space : zone.getSpaces()) {
                SensorStatus sensor = space.getSensorStatus();
                if (sensor == SensorStatus::OFFLINE) {
                    if (chance(rng) < 0.35) space.setSensorStatus(SensorStatus::ACTIVE);
                    continue;
                }
                // Rare simulated sensor outage; unavailable spaces are never counted as free.
                if (chance(rng) < 0.008) {
                    space.setSensorStatus(SensorStatus::OFFLINE);
                    continue;
                }
                if (chance(rng) < 0.30) {
                    bool occupied = space.getStatus() == SpaceStatus::OCCUPIED;
                    space.applySimulatedReading(occupied ? false : true);
                }
            }
        }
    }
}

// Add Zone
void ParkingManager::addZone(ParkingZone zone) {
    zones.push_back(zone);
}

// Find Zone
ParkingZone* ParkingManager::findZone(string zoneId) {
    for (ParkingZone& z : zones) {
        if (z.getZoneId() == zoneId) {
            return &z;
        }
    }

    return nullptr;
}

// Add Parking Space
bool ParkingManager::addParkingSpace(string zoneId, ParkingSpace space) {
    ParkingZone* zone = findZone(zoneId);

    if (zone == nullptr) {
        return false;
    }

    zone->addSpace(space);
    return true;
}

// Get Available Spaces in a Zone
int ParkingManager::getAvailableSpaces(string zoneId) {
    ParkingZone* zone = findZone(zoneId);

    if (zone == nullptr) {
        return 0;
    }

    return zone->getAvailableSpaces();
}

// Get Total Available Spaces
int ParkingManager::getTotalAvailableSpaces() const {
    int total = 0;

    for (const ParkingZone& zone : zones) {
        total += zone.getAvailableSpaces();
    }

    return total;
}

// Update Space Status
bool ParkingManager::updateSpaceStatus(string zoneId, string spaceId,
                                       SpaceStatus status) {
    ParkingZone* zone = findZone(zoneId);

    if (zone == nullptr) {
        return false;
    }

    return zone->updateSpaceStatus(spaceId, status);
}

vector<ParkingZone> ParkingManager::getAllZones() const {
    return zones;
}

ParkingZone* ParkingManager::findZoneByCategory(UserCategory category) {
    for (ParkingZone& z : zones) {
        if (z.getAllowedCategory() == category) {
            return &z;
        }
    }

    return nullptr;
}

ZoneAvailability ParkingManager::getAvailabilityFor(UserCategory category) {
    ZoneAvailability info;
    ParkingZone* zone = findZoneByCategory(category);

    if (zone == nullptr) {
        info.notification = "No parking zone is configured for your category.";
        return info;
    }

    info.zoneFound = true;
    info.zoneId = zone->getZoneId();
    info.zoneName = zone->getZoneName();
    info.total = zone->getTotalSpaces();
    info.available = zone->getAvailableSpaces();
    info.occupied = zone->getOccupiedSpaces();
    info.offline = zone->getOfflineSpaces();
    info.full = (info.available == 0);

    if (info.full) {
        info.notification =
            "No parking spaces are available in your designated parking zone.";
    }

    return info;
}

bool ParkingManager::receiveSensorData(string zoneId, string spaceId,
                                       ParkingSensor& sensor, bool occupied) {
    ParkingZone* zone = findZone(zoneId);
    if (zone == nullptr) {
        return false;
    }

    ParkingSpace* space = zone->findSpace(spaceId);
    if (space == nullptr || sensor.getSensorStatus() != SensorStatus::ACTIVE ||
        space->getSensorStatus() != SensorStatus::ACTIVE) {
        return false;
    }

    sensor.sendOccupancyData(*space, occupied);
    return true;
}
