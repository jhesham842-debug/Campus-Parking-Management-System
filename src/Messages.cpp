#include "Messages.h"
#include "Validation.h"

using namespace std;

namespace feedback {

string vehicleRegistration(RegisterResult result, int maxVehicles,
                           const vector<string>& missingFields) {
    switch (result) {
        case RegisterResult::OK:
            return "Vehicle submitted. Waiting for administrator approval.";

        case RegisterResult::LIMIT_REACHED:
            return "Maximum limit reached: you can register up to " +
                   to_string(maxVehicles) + " vehicle(s).";

        case RegisterResult::DUPLICATE_PLATE:
            return "This plate number is already registered.";

        case RegisterResult::DUPLICATE_LICENSE:
            return validation::vehicleLicenseTakenRule();

        case RegisterResult::INVALID_PLATE:
            return validation::plateRule();

        case RegisterResult::INVALID_EXPIRY:
            return validation::licenseExpiryRule();

        case RegisterResult::INVALID_DATA: {
            if (missingFields.empty()) {
                return "Invalid vehicle information.";
            }
            string text = "Missing required information: ";
            for (size_t i = 0; i < missingFields.size(); ++i) {
                if (i > 0) text += ", ";
                text += missingFields[i];
            }
            return text + ".";
        }
    }
    return "";
}

string permitApplication(PermitApplyResult result, const string& permitId) {
    switch (result) {
        case PermitApplyResult::OK:
            // One sentence per line.
            return "Permit application submitted.\n"
                   "Permit ID: " + permitId + ".\n"
                   "Status: PENDING, waiting for administrator approval.";

        case PermitApplyResult::NO_VEHICLE_SELECTED:
            return "Please select a vehicle before submitting the permit application.";

        case PermitApplyResult::VEHICLE_NOT_APPROVED:
            return "The vehicle must be approved by an administrator first.";

        case PermitApplyResult::ACTIVE_PERMIT_EXISTS:
            return "This vehicle already has a pending or valid permit.";

        case PermitApplyResult::CATEGORY_NOT_ALLOWED:
            return "This permit type is not available for your account category.";

        case PermitApplyResult::INVALID_DATA:
            return "Invalid or missing information.";
    }
    return "";
}

} // namespace feedback
