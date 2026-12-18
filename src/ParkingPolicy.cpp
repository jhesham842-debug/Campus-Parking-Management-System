#include "ParkingPolicy.h"

ParkingPolicy::ParkingPolicy() {
    fineAmounts[0] = 100;
    fineAmounts[1] = 150;
    fineAmounts[2] = 200;
    fineAmounts[3] = 250;
}

double ParkingPolicy::getFineAmount(ViolationType type) const {
    return fineAmounts[static_cast<int>(type)];
}

void ParkingPolicy::setFineAmount(ViolationType type, double amount) {
    fineAmounts[static_cast<int>(type)] = amount;
}
