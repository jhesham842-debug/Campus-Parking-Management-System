
#ifndef PARKINGMANAGER_H
#define PARKINGMANAGER_H

#include <vector>
#include <string>
#include <thread>
#include <atomic>
#include "Parking.h"

using namespace std;

// What a user sees for the zone designated to their category.
struct ZoneAvailability {
    bool zoneFound = false;
    string zoneId;
    string zoneName;
    int total = 0;
    int available = 0;
    int occupied = 0;
    int offline = 0;
    bool full = false;          // no space is available right now
    string notification;        // empty when there is nothing to warn about
};

class ParkingManager {
private:
    vector<ParkingZone> zones;
    std::thread simulationThread;
    std::atomic<bool> simulationRunning{false};
    void simulationLoop();

public:
    ParkingManager() = default;
    ~ParkingManager();
    ParkingManager(const ParkingManager&) = delete;
    ParkingManager& operator=(const ParkingManager&) = delete;
    void startAutomaticSimulation();
    void stopAutomaticSimulation();
    void addZone(ParkingZone zone);
    vector<ParkingZone> getAllZones() const;

    ParkingZone* findZone(string zoneId);
    ParkingZone* findZoneByCategory(UserCategory category);

    bool addParkingSpace(string zoneId, ParkingSpace space);

    int getAvailableSpaces(string zoneId);

    int getTotalAvailableSpaces() const;

    ZoneAvailability getAvailabilityFor(UserCategory category);

    // A sensor reports that a space became occupied (true) or free (false).
    // Returns false when the zone or space is unknown or the sensor is faulty.
    bool receiveSensorData(string zoneId, string spaceId,
                           ParkingSensor& sensor, bool occupied);

    bool updateSpaceStatus(string zoneId, string spaceId,
                           SpaceStatus status);
};

#endif

