#ifndef COMPLAINT_H
#define COMPLAINT_H

#include <iostream>
#include <string>
#include <ctime>
#include "Enums.h"

using namespace std;

class Complaint {
private:
    string complaintId;
    string userId;
    string subject;
    string description;
    time_t submissionDate;
    ComplaintStatus status;
    string adminResponse;

public:
    Complaint(string id, string uId, string desc, string subj = "");

    void updateStatus(ComplaintStatus newStatus);
    void addAdminResponse(string response);

    string getComplaintDetails() const;
    ComplaintStatus getStatus() const;
    string getComplaintId() const;
    string getUserId() const;
    string getSubject() const;
    time_t getSubmissionDate() const;
    string getDescription() const;
    string getAdminResponse() const;

    void restoreState(time_t savedDate, ComplaintStatus savedStatus,
                      string savedResponse);
};

#endif
