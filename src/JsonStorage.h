#ifndef JSONSTORAGE_H
#define JSONSTORAGE_H

#include <string>
#include "IDataStorage.h"
#include "UserManager.h"
#include "StaffManager.h"
#include "VehicleManager.h"
#include "PermitManager.h"
#include "ViolationManager.h"
#include "ComplaintManager.h"
#include "ParkingManager.h"

using namespace std;

// Keeps the whole system in one local JSON file.
class JsonStorage : public IDataStorage {
private:
    string filePath;

    UserManager& users;
    StaffManager& staff;
    VehicleManager& vehicles;
    PermitManager& permits;
    ViolationManager& violations;
    ComplaintManager& complaints;
    ParkingManager& parking;

public:
    JsonStorage(const string& path,
                UserManager& userManager,
                StaffManager& staffManager,
                VehicleManager& vehicleManager,
                PermitManager& permitManager,
                ViolationManager& violationManager,
                ComplaintManager& complaintManager,
                ParkingManager& parkingManager);

    // Writes everything to the file. Returns false if the file cannot be written.
    bool save() override;

    // Reads the file back into the managers.
    // Returns false when there is no file yet or when it cannot be read.
    bool load() override;
};

#endif
