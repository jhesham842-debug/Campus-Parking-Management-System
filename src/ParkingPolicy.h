#ifndef PARKINGPOLICY_H
#define PARKINGPOLICY_H

#include <iostream>
#include <string>
#include "Enums.h"

using namespace std;

class ParkingPolicy {
private:
    double fineAmounts[4];

public:
    ParkingPolicy();

    double getFineAmount(ViolationType type) const;
    void setFineAmount(ViolationType type, double amount);
};

#endif
