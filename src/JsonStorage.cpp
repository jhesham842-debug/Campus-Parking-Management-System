#include "JsonStorage.h"
#include "QrSigner.h"
#include "UserTypes.h"
#include "json.hpp"

#include <cstdio>
#include <fstream>
#include <memory>
#include <vector>

using json = nlohmann::json;

// ------------------------------------------------------------------ enums
// The names are stored as text so the JSON file is easy to read.
// The order must be the same as in Enums.h.

static const vector<string> CATEGORY_NAMES = {"STUDENT", "STAFF", "VISITOR"};
static const vector<string> REGISTRATION_NAMES = {"PENDING", "APPROVED", "REJECTED"};
static const vector<string> PERMIT_NAMES = {"PENDING", "APPROVED", "REJECTED", "EXPIRED"};
static const vector<string> SPACE_NAMES = {"AVAILABLE", "OCCUPIED", "OUT_OF_SERVICE"};
static const vector<string> SENSOR_NAMES = {"ACTIVE", "OFFLINE", "FAULTY"};
static const vector<string> VIOLATION_TYPE_NAMES = {"WRONG_ZONE", "NO_PERMIT", "EXPIRED_PERMIT", "OVERSTAY"};
static const vector<string> VIOLATION_STATUS_NAMES = {"RECORDED", "CONFIRMED", "REJECTED"};
static const vector<string> PAYMENT_NAMES = {"UNPAID", "PAID"};
static const vector<string> COMPLAINT_NAMES = {"SUBMITTED", "IN_REVIEW", "RESOLVED"};

template <typename E>
static string nameOf(E value, const vector<string>& names) {
    return names[static_cast<size_t>(value)];
}

template <typename E>
static E valueOf(const string& text, const vector<string>& names, E fallback) {
    for (size_t i = 0; i < names.size(); i++) {
        if (names[i] == text) {
            return static_cast<E>(i);
        }
    }

    return fallback;
}

// ------------------------------------------------------------------ helpers

static const int FILE_VERSION = 1;

static json userToJson(const User& u) {
    json j;
    j["id"] = u.getUserId();
    j["name"] = u.getName();
    j["email"] = u.getEmail();
    j["password"] = u.getPasswordHash();
    j["category"] = nameOf(u.getCategory(), CATEGORY_NAMES);
    j["phone"] = u.getPhone();
    j["nationalId"] = u.getNationalId();
    j["drivingLicense"] = u.getDrivingLicense();
    j["active"] = u.isActive();

    if (const Student* s = dynamic_cast<const Student*>(&u)) {
        j["studentId"] = s->getStudentId();
    }
    else if (const UniversityStaff* t = dynamic_cast<const UniversityStaff*>(&u)) {
        j["staffId"] = t->getStaffId();
        j["department"] = t->getDepartment();
    }
    else if (const Visitor* v = dynamic_cast<const Visitor*>(&u)) {
        j["visitPurpose"] = v->getVisitPurpose();
        j["organization"] = v->getOrganization();
    }

    return j;
}

static unique_ptr<User> userFromJson(const json& j) {
    string id = j.at("id");
    string name = j.at("name");
    string email = j.at("email");
    string password = j.at("password");
    UserCategory category = valueOf(string(j.at("category")), CATEGORY_NAMES, UserCategory::STUDENT);

    unique_ptr<User> user;

    if (category == UserCategory::STUDENT) {
        user.reset(new Student(id, name, email, password,
                               j.value("studentId", "")));
    }
    else if (category == UserCategory::STAFF) {
        user.reset(new UniversityStaff(id, name, email, password,
                                       j.value("staffId", ""),
                                       j.value("department", "")));
    }
    else {
        user.reset(new Visitor(id, name, email, password,
                               j.value("visitPurpose", ""),
                               j.value("organization", "")));
    }

    user->setPhone(j.value("phone", ""));
    user->setNationalId(j.value("nationalId", ""));
    user->setDrivingLicense(j.value("drivingLicense", ""));
    user->setAccountStatus(j.value("active", true));

    return user;
}

// ---- staff accounts (Parking Administrator and Security Personnel) ----
static const vector<string> STAFF_ROLE_NAMES = {"PARKING_ADMIN", "SECURITY"};

static json staffToJson(const StaffUser& s) {
    json j;
    j["role"] = nameOf(s.getRole(), STAFF_ROLE_NAMES);
    j["id"] = s.getStaffId();
    j["name"] = s.getName();
    j["email"] = s.getEmail();
    j["password"] = s.getPasswordHash();
    j["phone"] = s.getPhone();

    if (const Administrator* a = dynamic_cast<const Administrator*>(&s)) {
        j["twoFactor"] = a->getTwoFactorCode();
    }

    return j;
}

static unique_ptr<StaffUser> staffFromJson(const json& j) {
    const string roleName = j.value("role", string());
    string id = j.at("id");
    string name = j.at("name");
    string email = j.at("email");
    string password = j.at("password");
    string phone = j.value("phone", "");
    string twoFactor = j.value("twoFactor", "");

    if (roleName == "PARKING_ADMIN") {
        return unique_ptr<StaffUser>(new ParkingAdministrator(id, name, email, password, phone, twoFactor));
    }
    if (roleName == "SECURITY") {
        return unique_ptr<StaffUser>(new SecurityPersonnel(id, name, email, password, phone));
    }

    // Legacy SYSTEM_ADMIN accounts are intentionally ignored. They are not
    // converted to Security Personnel or granted another role.
    return unique_ptr<StaffUser>();
}

static json vehicleToJson(const Vehicle& v) {
    json j;
    j["licenseNumber"] = v.getLicenseNumber();
    j["plate"] = v.getPlateNumber();
    j["model"] = v.getModel();
    j["color"] = v.getColor();
    j["ownerId"] = v.getOwnerId();
    j["licenseExpiry"] = v.getLicenseExpiry();
    j["status"] = nameOf(v.getStatus(), REGISTRATION_NAMES);
    j["rejectionReason"] = v.getRejectionReason();
    return j;
}

static Vehicle vehicleFromJson(const json& j) {
    Vehicle vehicle(j.at("licenseNumber"), j.at("plate"), j.at("model"),
                    j.at("color"), j.value("ownerId", ""),
                    j.value("licenseExpiry", ""));

    RegistrationStatus status = valueOf(string(j.value("status", "PENDING")),
                                        REGISTRATION_NAMES,
                                        RegistrationStatus::PENDING);

    if (status == RegistrationStatus::APPROVED) {
        vehicle.approve();
    }
    else if (status == RegistrationStatus::REJECTED) {
        vehicle.reject(j.value("rejectionReason", ""));
    }

    return vehicle;
}

static json permitToJson(const ParkingPermit& p) {
    json j;
    j["id"] = p.getPermitId();
    j["type"] = p.getPermitType();
    j["ownerId"] = p.getOwnerId();
    j["plate"] = p.getPlateNumber();
    j["status"] = nameOf(p.getStatus(), PERMIT_NAMES);
    j["zoneId"] = p.getZoneId();
    j["qrCode"] = p.getQRCode();
    j["holderName"] = p.getHolderName();
    j["vehicleInfo"] = p.getVehicleInfo();
    j["rejectionReason"] = p.getRejectionReason();
    j["applicationDate"] = static_cast<long long>(p.getApplicationDate());
    j["issueDate"] = static_cast<long long>(p.getIssueDate());
    j["expiryDate"] = static_cast<long long>(p.getExpiryDate());
    j["applicationSubmitted"] = p.isApplicationSubmitted();

    if (const RegularPermit* r = dynamic_cast<const RegularPermit*>(&p)) {
        j["academicYear"] = r->getAcademicYear();
        j["renewalRequest"] = r->isRenewalRequest();
        j["requestedAcademicYear"] = r->getRequestedAcademicYear();
    }
    else if (const VisitorPermit* v = dynamic_cast<const VisitorPermit*>(&p)) {
        j["visitDate"] = static_cast<long long>(v->getVisitDate());
    }

    return j;
}

static unique_ptr<ParkingPermit> permitFromJson(const json& j) {
    string id = j.at("id");
    string type = j.value("type", "REGULAR");

    unique_ptr<ParkingPermit> permit;

    if (type == "VISITOR") {
        permit.reset(new VisitorPermit(id, static_cast<time_t>(j.value("visitDate", 0LL))));
    }
    else {
        unique_ptr<RegularPermit> regular(new RegularPermit(id, j.value("academicYear", "")));
        regular->restoreRenewalRequest(j.value("renewalRequest", false),
                                      j.value("requestedAcademicYear", ""));
        permit = std::move(regular);
    }

    // Owner/vehicle text must be known before restoreState (it may draw the QR).
    permit->setHolderDetails(j.value("holderName", ""), j.value("vehicleInfo", ""));

    permit->restoreState(
        valueOf(string(j.value("status", "PENDING")), PERMIT_NAMES, PermitStatus::PENDING),
        static_cast<time_t>(j.value("applicationDate", 0LL)),
        static_cast<time_t>(j.value("issueDate", 0LL)),
        static_cast<time_t>(j.value("expiryDate", 0LL)),
        j.value("qrCode", ""),
        j.value("rejectionReason", ""),
        j.value("ownerId", ""),
        j.value("plate", ""),
        j.value("zoneId", ""),
        j.value("applicationSubmitted", true));

    return permit;
}

static json violationToJson(const Violation& v) {
    json j;
    j["id"] = v.getViolationId();
    j["plate"] = v.getPlateNumber();
    j["type"] = nameOf(v.getViolationType(), VIOLATION_TYPE_NAMES);
    j["description"] = v.getDescription();
    j["date"] = static_cast<long long>(v.getViolationDate());
    j["status"] = nameOf(v.getStatus(), VIOLATION_STATUS_NAMES);
    return j;
}

static Violation violationFromJson(const json& j) {
    Violation violation(j.at("id"), j.at("plate"),
                        valueOf(string(j.value("type", "WRONG_ZONE")),
                                VIOLATION_TYPE_NAMES, ViolationType::WRONG_ZONE),
                        j.value("description", ""));

    violation.restoreState(
        static_cast<time_t>(j.value("date", 0LL)),
        valueOf(string(j.value("status", "RECORDED")),
                VIOLATION_STATUS_NAMES, ViolationStatus::RECORDED));

    return violation;
}

static json fineToJson(const Fine& f) {
    json j;
    j["id"] = f.getFineId();
    j["violationId"] = f.getViolationId();
    j["userId"] = f.getUserId();
    j["amount"] = f.getAmount();
    j["issueDate"] = static_cast<long long>(f.getIssueDate());
    j["paymentStatus"] = nameOf(f.getPaymentStatus(), PAYMENT_NAMES);
    return j;
}

static Fine fineFromJson(const json& j) {
    Fine fine(j.at("id"), j.at("violationId"), j.at("amount").get<double>(),
              j.value("userId", ""));

    fine.restoreState(
        static_cast<time_t>(j.value("issueDate", 0LL)),
        valueOf(string(j.value("paymentStatus", "UNPAID")),
                PAYMENT_NAMES, PaymentStatus::UNPAID));

    return fine;
}

static json complaintToJson(const Complaint& c) {
    json j;
    j["id"] = c.getComplaintId();
    j["userId"] = c.getUserId();
    j["subject"] = c.getSubject();
    j["description"] = c.getDescription();
    j["date"] = static_cast<long long>(c.getSubmissionDate());
    j["status"] = nameOf(c.getStatus(), COMPLAINT_NAMES);
    j["adminResponse"] = c.getAdminResponse();
    return j;
}

static Complaint complaintFromJson(const json& j) {
    Complaint complaint(j.at("id"), j.at("userId"),
                        j.value("description", ""), j.value("subject", ""));

    complaint.restoreState(
        static_cast<time_t>(j.value("date", 0LL)),
        valueOf(string(j.value("status", "SUBMITTED")),
                COMPLAINT_NAMES, ComplaintStatus::SUBMITTED),
        j.value("adminResponse", ""));

    return complaint;
}

// ------------------------------------------------------------------ class

JsonStorage::JsonStorage(const string& path,
                         UserManager& userManager,
                         StaffManager& staffManager,
                         VehicleManager& vehicleManager,
                         PermitManager& permitManager,
                         ViolationManager& violationManager,
                         ComplaintManager& complaintManager,
                         ParkingManager& parkingManager)
    : filePath(path),
      users(userManager),
      staff(staffManager),
      vehicles(vehicleManager),
      permits(permitManager),
      violations(violationManager),
      complaints(complaintManager),
      parking(parkingManager) {
}

bool JsonStorage::save() {
    json data;
    data["version"] = FILE_VERSION;

    // Secret key that signs the permit QR codes; keeping it in the file lets
    // QR codes stay valid after the program is restarted.
    data["qrSecret"] = qrsign::keyHex();

    data["counters"] = {
        {"permit", permits.getPermitCounter()},
        {"complaint", complaints.getComplaintCounter()},
        {"violation", violations.getViolationCounter()},
        {"fine", violations.getFineCounter()}
    };

    data["users"] = json::array();
    for (User* u : users.getAllUsers()) {
        data["users"].push_back(userToJson(*u));
    }

    data["staff"] = json::array();
    for (const StaffUser* s : staff.getAllStaff()) {
        data["staff"].push_back(staffToJson(*s));
    }

    data["vehicles"] = json::array();
    for (const Vehicle& v : vehicles.getAllVehicles()) {
        data["vehicles"].push_back(vehicleToJson(v));
    }

    data["permits"] = json::array();
    for (ParkingPermit* p : permits.getAllPermits()) {
        data["permits"].push_back(permitToJson(*p));
    }

    data["violations"] = json::array();
    for (const Violation& v : violations.getAllViolations()) {
        data["violations"].push_back(violationToJson(v));
    }

    data["fines"] = json::array();
    for (const Fine& f : violations.getAllFines()) {
        data["fines"].push_back(fineToJson(f));
    }

    data["complaints"] = json::array();
    for (const Complaint& c : complaints.getAllComplaints()) {
        data["complaints"].push_back(complaintToJson(c));
    }

    data["parkingSpaces"] = json::array();
    for (const ParkingZone& zone : parking.getAllZones()) {
        for (const ParkingSpace& space : zone.getSpaces()) {
            json s;
            s["zoneId"] = zone.getZoneId();
            s["spaceId"] = space.getSpaceId();
            s["status"] = nameOf(space.getStatus(), SPACE_NAMES);
            s["sensorId"] = space.getSensorId();
            s["sensorStatus"] = nameOf(space.getSensorStatus(), SENSOR_NAMES);
            s["lastUpdated"] = static_cast<long long>(space.getLastUpdated());
            data["parkingSpaces"].push_back(s);
        }
    }

    // Write to a temporary file first, so a failure in the middle of writing
    // can never destroy the previous good file.
    string tempPath = filePath + ".tmp";

    {
        ofstream out(tempPath.c_str());
        if (!out) {
            return false;
        }

        out << data.dump(2);
        out.flush();

        if (!out) {
            return false;
        }
    }

    std::remove(filePath.c_str());
    return std::rename(tempPath.c_str(), filePath.c_str()) == 0;
}

bool JsonStorage::load() {
    ifstream in(filePath.c_str());
    if (!in) {
        return false;   // first run: no file yet
    }

    try {
        json data = json::parse(in);
        in.close();

        // The signing key must be restored before permits are restored.
        qrsign::setKeyHex(data.value("qrSecret", ""));

        for (const json& j : data.value("users", json::array())) {
            users.addUser(userFromJson(j));
        }

        // Older files have no "staff" list: nothing is restored then.
        for (const json& j : data.value("staff", json::array())) {
            staff.restoreStaff(staffFromJson(j));
        }

        for (const json& j : data.value("vehicles", json::array())) {
            vehicles.restoreVehicle(vehicleFromJson(j));
        }

        for (const json& j : data.value("permits", json::array())) {
            permits.restorePermit(permitFromJson(j));
        }

        for (const json& j : data.value("violations", json::array())) {
            violations.restoreViolation(violationFromJson(j));
        }

        for (const json& j : data.value("fines", json::array())) {
            violations.restoreFine(fineFromJson(j));
        }

        for (const json& j : data.value("complaints", json::array())) {
            complaints.addComplaint(complaintFromJson(j));
        }

        // Zones are created by the program at start-up; only the state of
        // each space is restored here.
        for (const json& j : data.value("parkingSpaces", json::array())) {
            const string zoneId = j.at("zoneId");
            const string spaceId = j.at("spaceId");
            ParkingZone* zone = parking.findZone(zoneId);
            ParkingSpace* space = zone ? zone->findSpace(spaceId) : nullptr;
            if (space) {
                string savedSensorId = j.value("sensorId", "SEN-" + spaceId);
                (void)savedSensorId; // IDs are deterministic from the space ID.
                SensorStatus sensorStatus = valueOf(
                    string(j.value("sensorStatus", "ACTIVE")), SENSOR_NAMES, SensorStatus::ACTIVE);
                SpaceStatus savedStatus = valueOf(
                    string(j.value("status", "AVAILABLE")), SPACE_NAMES, SpaceStatus::AVAILABLE);
                time_t lastUpdated = static_cast<time_t>(j.value("lastUpdated", 0LL));
                space->restorePersistedState(savedStatus, sensorStatus, lastUpdated);
            }
        }

        json counters = data.value("counters", json::object());
        permits.setPermitCounter(counters.value("permit", 0));
        complaints.setComplaintCounter(counters.value("complaint", 0));
        violations.setCounters(counters.value("violation", 0),
                               counters.value("fine", 0));

        return true;
    }
    catch (const std::exception&) {
        // The file exists but is damaged. Keep a copy so nothing is lost,
        // and let the program start with an empty system.
        in.close();
        string backupPath = filePath + ".corrupt";
        std::remove(backupPath.c_str());
        std::rename(filePath.c_str(), backupPath.c_str());
        return false;
    }
}
