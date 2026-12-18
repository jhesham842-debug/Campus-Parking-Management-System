
#ifndef COMPLAINTCONTROLLER_H
#define COMPLAINTCONTROLLER_H

#include "ComplaintManager.h"

class ComplaintController {
private:
    ComplaintManager& complaintManager;

public:
    ComplaintController(ComplaintManager& manager);

    void addComplaint(Complaint c);

    string submitComplaint(string userId, string subject,
                           string description);

    int countBySubmissionMonth(int month, int year);

    Complaint* findComplaintById(string id);

    vector<Complaint> getComplaintsByUser(string userId);

    vector<Complaint> getComplaintsByStatus(ComplaintStatus status);

    bool reviewComplaint(string id,
                         ComplaintStatus newStatus,
                         string response);
};

#endif
