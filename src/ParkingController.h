
#ifndef PARKINGCONTROLLER_H
#define PARKINGCONTROLLER_H

#include "ParkingManager.h"

class ParkingController {
private:
    ParkingManager& parkingManager;

public:
    ParkingController(ParkingManager& manager);

    void addZone(ParkingZone zone);
    vector<ParkingZone> getAllZones() const;

    bool addParkingSpace(string zoneId, ParkingSpace space);

    ParkingZone* findZone(string zoneId);
    ParkingZone* findZoneForCategory(UserCategory category);

    int getAvailableSpaces(string zoneId);

    int getTotalAvailableSpaces();

    ZoneAvailability getAvailabilityFor(UserCategory category);

    bool receiveSensorData(string zoneId, string spaceId,
                           ParkingSensor& sensor, bool occupied);

    bool updateSpaceStatus(string zoneId,
                           string spaceId,
                           SpaceStatus status);
};

#endif
