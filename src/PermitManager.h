
#ifndef PERMITMANAGER_H
#define PERMITMANAGER_H

#include <memory>
#include <vector>
#include <string>
#include "Permit.h"
#include "User.h"

using namespace std;

// Text describing a car on the permit QR card, e.g. "Toyota Corolla (White)".
string vehicleDescription(const Vehicle& vehicle);

class PermitManager {
private:
    vector<ParkingPermit*> permits;
    vector<unique_ptr<ParkingPermit> > ownedPermits;
    int permitCounter;

    bool hasActivePermitForPlate(const string& plate, time_t now) const;

public:
    PermitManager();

    bool addPermit(ParkingPermit* permit);

    // Creates, numbers and stores a new permit application.
    PermitApplyResult applyForRegularPermit(const User& owner, Vehicle& vehicle,
                                            const string& academicYear,
                                            string& newPermitId);

    // Same, but for a vehicle picked from a list: nullptr means "none selected".
    PermitApplyResult applyForRegularPermit(const User& owner, Vehicle* vehicle,
                                            const string& academicYear,
                                            string& newPermitId);

    PermitApplyResult applyForVisitorPermit(const User& owner, Vehicle* vehicle,
                                            time_t visitDate,
                                            string& newPermitId);

    PermitApplyResult applyForVisitorPermit(const User& owner, Vehicle& vehicle,
                                            time_t visitDate,
                                            string& newPermitId);

    // Regular permits only: expired, or expiring within 30 days.
    bool renewPermit(const string& id, const string& ownerId,
                     const string& nextYear);

    bool assignZone(const string& id, const string& zoneId);

    vector<ParkingPermit*> getPermitsByOwner(const string& ownerId) const;

    ParkingPermit* findPermitById(string id);

    bool approvePermit(string id);

    bool rejectPermit(string id, string reason);

    vector<ParkingPermit*> getPermitsByStatus(PermitStatus status);

    vector<ParkingPermit*> getAllPermits();

    // Used by the storage layer.
    bool restorePermit(unique_ptr<ParkingPermit> permit);
    // Gives approved permits that still hold an old-style (link) QR a signed
    // one. Returns how many were upgraded; the caller should save afterwards.
    int upgradeLegacyQRCodes();
    int getPermitCounter() const;
    void setPermitCounter(int value);
};

#endif

