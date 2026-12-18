#include "Complaint.h"

Complaint::Complaint(string id, string uId, string desc, string subj) {
    complaintId = id;
    subject = subj;
    userId = uId;
    description = desc;
    submissionDate = time(nullptr);
    status = ComplaintStatus::SUBMITTED;
    adminResponse = "";
}

void Complaint::updateStatus(ComplaintStatus newStatus) {
    status = newStatus;
}

void Complaint::addAdminResponse(string response) {
    adminResponse = response;
}

string Complaint::getComplaintDetails() const {
    return "Complaint ID: " + complaintId +
           "\nUser ID: " + userId +
           "\nSubject: " + subject +
           "\nDescription: " + description +
           "\nAdmin Response: " + adminResponse;
}

ComplaintStatus Complaint::getStatus() const {
    return status;
}

string Complaint::getComplaintId() const { return complaintId; }
string Complaint::getUserId() const { return userId; }
string Complaint::getSubject() const { return subject; }
time_t Complaint::getSubmissionDate() const { return submissionDate; }

string Complaint::getDescription() const {
    return description;
}

string Complaint::getAdminResponse() const {
    return adminResponse;
}

void Complaint::restoreState(time_t savedDate, ComplaintStatus savedStatus,
                             string savedResponse) {
    submissionDate = savedDate;
    status = savedStatus;
    adminResponse = savedResponse;
}
