#ifndef MESSAGES_H
#define MESSAGES_H

#include <string>
#include <vector>
#include "Enums.h"

// The texts shown to people after a request. They live here (not inside the
// views) so the console and the automated acceptance tests use the very same
// wording.
namespace feedback {

std::string vehicleRegistration(RegisterResult result, int maxVehicles,
                                const std::vector<std::string>& missingFields);

std::string permitApplication(PermitApplyResult result,
                              const std::string& permitId);

} // namespace feedback

#endif
