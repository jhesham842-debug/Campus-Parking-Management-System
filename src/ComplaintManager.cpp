
#include "ComplaintManager.h"
#include <ctime>

// Add a new complaint
void ComplaintManager::addComplaint(Complaint c) {
    complaints.push_back(c);
}

// Find complaint by ID
Complaint* ComplaintManager::findComplaintById(string id) {
    for (Complaint& c : complaints) {
        if (c.getComplaintId() == id) {
            return &c;
        }
    }

    return nullptr;
}

// Get complaints belonging to a user
vector<Complaint> ComplaintManager::getComplaintsByUser(string userId) {
    vector<Complaint> result;

    for (Complaint& c : complaints) {
        if (c.getUserId() == userId) {
            result.push_back(c);
        }
    }

    return result;
}

// Get complaints by status
vector<Complaint> ComplaintManager::getComplaintsByStatus(ComplaintStatus status) {
    vector<Complaint> result;

    for (Complaint& c : complaints) {
        if (c.getStatus() == status) {
            result.push_back(c);
        }
    }

    return result;
}

bool ComplaintManager::reviewComplaint(
    string id,
    ComplaintStatus newStatus,
    string response) {

    Complaint* complaint = findComplaintById(id);

    if (complaint == nullptr) {
        return false;
    }

    if (response.empty()) {
        return false;
    }

    if (newStatus == ComplaintStatus::IN_REVIEW) {

        if (complaint->getStatus() != ComplaintStatus::SUBMITTED) {
            return false;
        }
    }
    else if (newStatus == ComplaintStatus::RESOLVED) {

        if (complaint->getStatus() != ComplaintStatus::IN_REVIEW) {
            return false;
        }
    }
    else {
        return false;
    }

    complaint->updateStatus(newStatus);
    complaint->addAdminResponse(response);

    return true;
}

ComplaintManager::ComplaintManager() : complaintCounter(0) {}

string ComplaintManager::submitComplaint(string userId, string subject,
                                         string description) {
    if (userId.empty() || subject.empty() || description.empty()) {
        return "";
    }

    string id = "C" + to_string(++complaintCounter);
    complaints.push_back(Complaint(id, userId, description, subject));
    return id;
}

int ComplaintManager::countBySubmissionMonth(int month, int year) const {
    int count = 0;
    for (const Complaint& c : complaints) {
        time_t t = c.getSubmissionDate();
        tm* parts = localtime(&t);
        if (parts && parts->tm_mon + 1 == month &&
            parts->tm_year + 1900 == year) {
            count++;
        }
    }
    return count;
}

vector<Complaint> ComplaintManager::getAllComplaints() const {
    return complaints;
}

int ComplaintManager::getComplaintCounter() const {
    return complaintCounter;
}

void ComplaintManager::setComplaintCounter(int value) {
    complaintCounter = value;
}
