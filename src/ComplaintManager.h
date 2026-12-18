
#ifndef COMPLAINTMANAGER_H
#define COMPLAINTMANAGER_H

#include <vector>
#include <string>
#include "Complaint.h"

using namespace std;

class ComplaintManager {
private:
    vector<Complaint> complaints;
    int complaintCounter;

public:
    ComplaintManager();

    // Creates a complaint with a generated ID; returns "" if data is invalid.
    string submitComplaint(string userId, string subject, string description);

    int countBySubmissionMonth(int month, int year) const;

    void addComplaint(Complaint c);

    Complaint* findComplaintById(string id);

    vector<Complaint> getComplaintsByUser(string userId);

    vector<Complaint> getComplaintsByStatus(ComplaintStatus status);

    bool reviewComplaint(string id,
                         ComplaintStatus newStatus,
                         string response);

    // Used by the storage layer.
    vector<Complaint> getAllComplaints() const;
    int getComplaintCounter() const;
    void setComplaintCounter(int value);
};

#endif


