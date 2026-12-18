#ifndef VIEWHELPERS_H
#define VIEWHELPERS_H

#include <cstdlib>
#include <ctime>
#include <functional>
#include <cctype>
#include <utility>
#include <iostream>
#include <string>
#include "Enums.h"
#include "Permit.h"
#include "Validation.h"

// Small presentation helpers shared by all console views.
namespace ui {

// The program sets this once (see main.cpp). The views only call autosave(),
// so they do not need to know how or where the data is stored.
inline std::function<void()>& saveHook() {
    static std::function<void()> hook;
    return hook;
}

inline void autosave() {
    if (saveHook()) {
        saveHook()();
    }
}

inline std::string readLine(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    if (!std::getline(std::cin, value)) {
        std::cout << "\nInput closed. Exiting.\n";
        autosave();
        std::exit(0);
    }
    return value;
}

// Keeps asking until the person types something.
inline std::string readNonEmpty(const std::string& prompt) {
    while (true) {
        std::string value = readLine(prompt);
        if (!value.empty()) return value;
        std::cout << "This field cannot be empty.\n";
    }
}

// Read one field and validate it immediately. Only the invalid field is
// requested again; values already accepted by the caller remain untouched.
template <typename Validator>
inline std::string readValidated(const std::string& prompt, Validator validate) {
    while (true) {
        std::string value = readLine(prompt);
        std::string error = validate(value);
        if (error.empty()) return value;
        std::cout << "Invalid input: " << error << "\n";
    }
}

inline std::string requiredText(const std::string& value, const std::string& field) {
    return validation::isBlank(value) ? field + " cannot be empty." : std::string();
}

inline std::string readMenuChoice(const std::string& prompt,
                                  const std::string& allowed) {
    return readValidated(prompt, [allowed](const std::string& value) {
        return value.size() == 1 && allowed.find(value[0]) != std::string::npos
            ? std::string() : "Choose one of the displayed options.";
    });
}

inline std::string readOneOf(const std::string& prompt,
                             const std::vector<std::string>& choices) {
    return readValidated(prompt, [choices](const std::string& value) {
        for (const std::string& choice : choices) if (value == choice) return std::string();
        return std::string("Choose one of the displayed options.");
    });
}

inline bool confirm(const std::string& prompt) {
    std::string answer = readLine(prompt + " (y/n): ");
    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

inline bool parseInt(const std::string& text, int& out) {
    try {
        size_t used = 0;
        int value = std::stoi(text, &used);
        if (used != text.size()) return false;
        out = value;
        return true;
    } catch (...) {
        return false;
    }
}

inline std::string formatDate(time_t t) {
    if (t == 0) return "-";
    std::tm* parts = std::localtime(&t);
    if (!parts) return "-";
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", parts);
    return buffer;
}

inline std::string toString(UserCategory c) {
    switch (c) {
        case UserCategory::STUDENT: return "STUDENT";
        case UserCategory::STAFF:   return "STAFF";
        case UserCategory::VISITOR: return "VISITOR";
    }
    return "UNKNOWN";
}

inline std::string toString(RegistrationStatus s) {
    switch (s) {
        case RegistrationStatus::PENDING:  return "PENDING";
        case RegistrationStatus::APPROVED: return "APPROVED";
        case RegistrationStatus::REJECTED: return "REJECTED";
    }
    return "UNKNOWN";
}

inline std::string toString(PermitStatus s) {
    switch (s) {
        case PermitStatus::PENDING:  return "PENDING";
        case PermitStatus::APPROVED: return "APPROVED";
        case PermitStatus::REJECTED: return "REJECTED";
        case PermitStatus::EXPIRED:  return "EXPIRED";
    }
    return "UNKNOWN";
}

inline std::string toString(ViolationType t) {
    switch (t) {
        case ViolationType::WRONG_ZONE:     return "WRONG_ZONE";
        case ViolationType::NO_PERMIT:      return "NO_PERMIT";
        case ViolationType::EXPIRED_PERMIT: return "EXPIRED_PERMIT";
        case ViolationType::OVERSTAY:       return "OVERSTAY";
    }
    return "UNKNOWN";
}

inline std::string toString(ViolationStatus s) {
    switch (s) {
        case ViolationStatus::RECORDED:  return "RECORDED";
        case ViolationStatus::CONFIRMED: return "CONFIRMED";
        case ViolationStatus::REJECTED:  return "REJECTED";
    }
    return "UNKNOWN";
}

inline std::string toString(PaymentStatus s) {
    return s == PaymentStatus::PAID ? "PAID" : "UNPAID";
}

inline std::string toString(ComplaintStatus s) {
    switch (s) {
        case ComplaintStatus::SUBMITTED: return "SUBMITTED";
        case ComplaintStatus::IN_REVIEW: return "IN_REVIEW";
        case ComplaintStatus::RESOLVED:  return "RESOLVED";
    }
    return "UNKNOWN";
}

// An approved permit whose expiry has passed is shown as EXPIRED.
inline std::string permitStatusText(const ParkingPermit& p, time_t now) {
    if (p.getStatus() == PermitStatus::APPROVED && !p.isValid(now)) {
        return "EXPIRED";
    }
    return toString(p.getStatus());
}

inline std::string permitTypeText(const ParkingPermit& p) {
    return dynamic_cast<const VisitorPermit*>(&p) ? "Visitor" : "Regular";
}

inline std::string permitSummary(const ParkingPermit& p,
                                 const std::string& zoneName, time_t now) {
    std::string text =
        "Permit ID: " + p.getPermitId() +
        "\nType: " + permitTypeText(p) +
        "\nPlate: " + p.getPlateNumber() +
        "\nStatus: " + permitStatusText(p, now) +
        "\nZone: " + (zoneName.empty() ? "Not assigned" : zoneName);

    if (p.getStatus() == PermitStatus::APPROVED) {
        text += "\nExpires: " + formatDate(p.getExpiryDate()) +
                "\nQR text (signed): " + p.getQRCode() +
                "\nQR image: " + p.getQRCodeImagePath();
    } else if (p.getStatus() == PermitStatus::REJECTED) {
        text += "\nRejection reason: " + p.getRejectionReason();
    }
    return text;
}

// Compact card used by the administrator's "View All Permits" list: only the
// facts the administrator needs, each one once (no QR text or image path).
inline std::string permitAdminCard(const ParkingPermit& p, const std::string& zoneName,
                                   const std::string& ownerText, time_t now) {
    std::string type = permitTypeText(p);
    const RegularPermit* regular = dynamic_cast<const RegularPermit*>(&p);
    if (regular && regular->isRenewalRequest()) type += " (renewal request)";

    std::string vehicle = p.getPlateNumber();
    if (!p.getVehicleInfo().empty()) vehicle += " - " + p.getVehicleInfo();

    std::string text =
        "[" + p.getPermitId() + "] " + type + " - " + permitStatusText(p, now) +
        "\n  Owner   : " + ownerText +
        "\n  Vehicle : " + vehicle +
        "\n  Zone    : " + (zoneName.empty() ? "Not assigned" : zoneName);

    if (p.getStatus() == PermitStatus::APPROVED) {
        text += "\n  Valid   : " + formatDate(p.getIssueDate()) + "  ->  " +
                formatDate(p.getExpiryDate());
    } else if (p.getStatus() == PermitStatus::REJECTED) {
        text += "\n  Reason  : " + p.getRejectionReason();
    } else {
        text += "\n  Applied : " + formatDate(p.getApplicationDate());
    }
    return text;
}

} // namespace ui

#endif
