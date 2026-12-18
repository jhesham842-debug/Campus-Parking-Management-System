
#ifndef PARKINGREPORT_H
#define PARKINGREPORT_H

#include <iostream>
#include <string>
#include <ctime>

using namespace std;

class ParkingReport {
private:
    string reportId;
    int reportMonth;
    int reportYear;
    time_t generatedDate;
    int totalViolations;
    int totalComplaints;

public:
    ParkingReport(string id);

    void collectParkingData(int month, int year,
                            int violations, int complaints);

    string generateMonthlyReport();

    int getTotalViolations() const;
    int getTotalComplaints() const;
};

#endif

