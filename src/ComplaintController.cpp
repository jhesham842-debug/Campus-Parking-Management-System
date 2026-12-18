
#include "ComplaintController.h"

// Constructor
ComplaintController::ComplaintController(ComplaintManager& manager)
    : complaintManager(manager) {
}

// Add a new complaint
void ComplaintController::addComplaint(Complaint c) {
    complaintManager.addComplaint(c);
}

// Find complaint by ID
Complaint* ComplaintController::findComplaintById(string id) {
    return complaintManager.findComplaintById(id);
}

// Get complaints belonging to a user
vector<Complaint> ComplaintController::getComplaintsByUser(string userId) {
    return complaintManager.getComplaintsByUser(userId);
}

// Get complaints by status
vector<Complaint> ComplaintController::getComplaintsByStatus(ComplaintStatus status) {
    return complaintManager.getComplaintsByStatus(status);
}

// Review a complaint
bool ComplaintController::reviewComplaint(
    string id,
    ComplaintStatus newStatus,
    string response) {

    return complaintManager.reviewComplaint(id, newStatus, response);
}

string ComplaintController::submitComplaint(string userId, string subject,
                                            string description) {
    return complaintManager.submitComplaint(userId, subject, description);
}

int ComplaintController::countBySubmissionMonth(int month, int year) {
    return complaintManager.countBySubmissionMonth(month, year);
}
