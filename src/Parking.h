#ifndef PARKING_H
#define PARKING_H

#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <mutex>
#include "Enums.h"

using namespace std;

class ParkingSpace {
private:
    string spaceId;
    SpaceStatus availabilityStatus;
    time_t lastUpdated;
    string sensorId;
    SensorStatus sensorStatus;
    mutable std::mutex stateMutex;

public:
    ParkingSpace(string id);
    ParkingSpace(const ParkingSpace& other);
    ParkingSpace& operator=(const ParkingSpace& other);

    void updateAvailability(SpaceStatus status);
    bool checkAvailability() const;

    string getSpaceId() const;
    SpaceStatus getStatus() const;
    string getSensorId() const;
    SensorStatus getSensorStatus() const;
    time_t getLastUpdated() const;
    void applySimulatedReading(bool occupied);
    void setSensorStatus(SensorStatus status);
    void restorePersistedState(SpaceStatus space, SensorStatus sensor, time_t updated);
};

class ParkingZone {
private:
    string zoneId;
    string zoneName;
    UserCategory allowedCategory;
    vector<ParkingSpace> spaces;

public:
    ParkingZone(string id, string name, UserCategory category);

    void addSpace(ParkingSpace space);
    int getAvailableSpaces() const;
    int getTotalSpaces() const;
    int getOccupiedSpaces() const;
    int getOfflineSpaces() const;
    bool updateSpaceStatus(string spaceId, SpaceStatus status);
    ParkingSpace* findSpace(string spaceId);

    string getZoneName() const;
    string getZoneId() const;
    UserCategory getAllowedCategory() const;
    const vector<ParkingSpace>& getSpaces() const;
    vector<ParkingSpace>& getSpaces();
};

class ParkingSensor {
private:
    string sensorId;
    SensorStatus sensorStatus;
    time_t lastUpdate;

public:
    ParkingSensor(string id);

    bool detectOccupancy() const;
    void sendOccupancyData(ParkingSpace& space, bool occupied);
    SensorStatus getSensorStatus() const;
};

#endif
