
#include "ParkingReport.h"

// Constructor
ParkingReport::ParkingReport(string id) {
    reportId = id;
    reportMonth = 0;
    reportYear = 0;
    generatedDate = 0;
    totalViolations = 0;
    totalComplaints = 0;
}

// Collect Parking Data
void ParkingReport::collectParkingData(int month, int year,
                                       int violations, int complaints) {
    reportMonth = month;
    reportYear = year;
    totalViolations = violations;
    totalComplaints = complaints;

    generatedDate = time(nullptr);
}

// Generate Monthly Report
string ParkingReport::generateMonthlyReport() {
    return "Report ID: " + reportId +
           "\nMonth: " + to_string(reportMonth) +
           "\nYear: " + to_string(reportYear) +
           "\nTotal Violations: " + to_string(totalViolations) +
           "\nTotal Complaints: " + to_string(totalComplaints);
}

// Get Total Violations
int ParkingReport::getTotalViolations() const {
    return totalViolations;
}

// Get Total Complaints
int ParkingReport::getTotalComplaints() const {
    return totalComplaints;
}
