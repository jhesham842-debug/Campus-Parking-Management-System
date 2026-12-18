
#ifndef PERMITCONTROLLER_H
#define PERMITCONTROLLER_H

#include "PermitManager.h"

class PermitController {
private:
    PermitManager& permitManager;

public:
    PermitController(PermitManager& manager);

    bool submitPermit(ParkingPermit* permit);

    PermitApplyResult applyForRegularPermit(const User& owner, Vehicle& vehicle,
                                            string academicYear,
                                            string& newPermitId);

    PermitApplyResult applyForRegularPermit(const User& owner, Vehicle* vehicle,
                                            string academicYear,
                                            string& newPermitId);

    PermitApplyResult applyForVisitorPermit(const User& owner, Vehicle* vehicle,
                                            time_t visitDate,
                                            string& newPermitId);

    PermitApplyResult applyForVisitorPermit(const User& owner, Vehicle& vehicle,
                                            time_t visitDate,
                                            string& newPermitId);

    bool renewPermit(string id, string ownerId, string nextYear);

    bool assignZone(string id, string zoneId);

    vector<ParkingPermit*> getPermitsByOwner(string ownerId);

    bool approvePermit(string id);

    bool rejectPermit(string id, string reason);

    ParkingPermit* findPermitById(string id);

    vector<ParkingPermit*> getPermitsByStatus(PermitStatus status);

    vector<ParkingPermit*> getAllPermits();
};

#endif

