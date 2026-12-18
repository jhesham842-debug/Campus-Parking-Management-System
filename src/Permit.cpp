
#include "Permit.h"
#include <filesystem>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include "QrSigner.h"

// ParkingPermit

ParkingPermit::ParkingPermit(string id) {
    permitId = id;
    applicationDate = 0;
    issueDate = 0;
    expiryDate = 0;
    status = PermitStatus::PENDING;
    qrCode = "";
    rejectionReason = "";
    applicationSubmitted = false;
}

bool ParkingPermit::submitApplication(Vehicle& v) {
    if (v.getStatus() == RegistrationStatus::APPROVED &&
        !applicationSubmitted) {

        applicationDate = time(nullptr);
        status = PermitStatus::PENDING;
        ownerId = v.getOwnerId();
        plateNumber = v.getPlateNumber();
        applicationSubmitted = true;

        return true;
    }

    return false;
}

void ParkingPermit::approve() {
    RegularPermit* regular = dynamic_cast<RegularPermit*>(this);
    const bool isRenewal = regular && regular->isRenewalRequest();
    const time_t previousIssueDate = issueDate;
    if (regular) regular->completeRenewal();
    status = PermitStatus::APPROVED;
    issueDate = time(nullptr);
    // Keep every reissued permit card distinct, even if approval happens in
    // the same clock second as the previous issue.
    if (isRenewal && issueDate < previousIssueDate + 60) issueDate = previousIssueDate + 60;
    expiryDate = calculateExpiry();
    generateQRCode();
}

time_t ParkingPermit::getExpiryDate() const {
    return expiryDate;
}

void ParkingPermit::reject(string reason) {
    status = PermitStatus::REJECTED;
    rejectionReason = reason;
    qrCode = "";
}

bool ParkingPermit::isValid(time_t now) const {
    return status == PermitStatus::APPROVED && now <= expiryDate;
}

void ParkingPermit::assignZone(string zone) {
    bool changed = (zoneId != zone);
    zoneId = zone;
    // The zone is part of the signed QR text, so an approved permit gets a
    // fresh QR when its zone changes (the old text no longer matches).
    if (changed && status == PermitStatus::APPROVED && !qrCode.empty()) {
        generateQRCode();
    }
}

static string safePermitFileName(const string& permitId) {
    string safeId;
    for (unsigned char ch : permitId) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_') safeId += char(ch);
        else safeId += '_';
    }
    return safeId;
}

// The QR text is signed with a secret key and contains the permit details, so
// no server or network is needed: any camera can read it, and only this
// program can tell a genuine code from a made-up one (see QrSigner.h).
string ParkingPermit::generateQRCode() {
    if (status != PermitStatus::APPROVED) return qrCode;

    qrsign::PermitCard card;
    card.id = permitId;
    card.type = getPermitType();
    card.owner = holderName;
    card.plate = plateNumber;
    card.vehicle = vehicleInfo;
    card.zone = zoneId;
    card.issued = issueDate;
    card.expiry = expiryDate;
    qrCode = qrsign::buildPayload(card);

    if (renderQRImage(false) != 0) {
        std::cerr << "Warning: QR image generation failed. Install Python 3 and "
                     "run generate_qr.py manually. QR text: " << qrCode << "\n";
    }
    return qrCode;
}

int ParkingPermit::renderQRImage(bool printToConsole) const {
    namespace fs = std::filesystem;
    if (qrCode.empty()) return -1;

    fs::path sourceDir;
#ifdef SMARTPARKING_SOURCE_DIR
    sourceDir = fs::path(SMARTPARKING_SOURCE_DIR);
#else
    sourceDir = fs::path(__FILE__).parent_path().parent_path();
    if (sourceDir.empty()) sourceDir = fs::current_path();
#endif
    fs::path script = sourceDir / "scripts" / "generate_qr.py";
    if (!fs::exists(script)) script = fs::current_path() / "scripts" / "generate_qr.py";

    fs::path outputDir = fs::current_path() / "QR_Codes";
    fs::create_directories(outputDir);
    string safeId = safePermitFileName(permitId);
    fs::path output = outputDir / (safeId + ".svg");
    fs::path textFile = outputDir / (safeId + ".txt");

    // The text goes through a UTF-8 file instead of the command line, so
    // quotes, '|' and non-English characters can never break the command.
    {
        std::ofstream out(textFile.string().c_str(), std::ios::binary);
        out << qrCode;
        if (!out) return -1;
    }

    auto quote = [](const string& value) {
#ifdef _WIN32
        string q = "\"";
        for (char c : value) { if (c == '\"') q += "\\\""; else q += c; }
        return q + "\"";
#else
        string q = "'";
        for (char c : value) { if (c == '\'') q += "'\\''"; else q += c; }
        return q + "'";
#endif
    };
    string args = quote(script.string()) + " " + quote("@" + textFile.string()) + " " +
                  quote(output.string()) + (printToConsole ? "" : " --quiet");
    int result = std::system(("python " + args).c_str());
#ifdef _WIN32
    if (result != 0) result = std::system(("py -3 " + args).c_str());
#endif
    if (result == 0 && !fs::exists(output)) result = -1;
    return result;
}

bool ParkingPermit::upgradeQRCode() {
    if (status != PermitStatus::APPROVED || qrsign::looksSigned(qrCode)) return false;
    generateQRCode();
    return true;
}

string ParkingPermit::getPermitDetails() const {
    return "Permit ID: " + permitId +
           "\nQR Code: " + qrCode +
           "\nRejection Reason: " + rejectionReason;
}

PermitStatus ParkingPermit::getStatus() const {
    return status;
}

string ParkingPermit::getQRCode() const {
    return qrCode;
}

string ParkingPermit::getQRCodeImagePath() const {
    return (std::filesystem::path("QR_Codes") / (safePermitFileName(permitId) + ".svg")).string();
}

string ParkingPermit::getPermitId() const {
    return permitId;
}

string ParkingPermit::getOwnerId() const {
    return ownerId;
}

string ParkingPermit::getPlateNumber() const {
    return plateNumber;
}

string ParkingPermit::getZoneId() const {
    return zoneId;
}

void ParkingPermit::setHolderDetails(const string& ownerName, const string& vehicleDescription) {
    holderName = ownerName;
    vehicleInfo = vehicleDescription;
}

string ParkingPermit::getHolderName() const {
    return holderName;
}

string ParkingPermit::getVehicleInfo() const {
    return vehicleInfo;
}

bool ParkingPermit::hasHolderDetails() const {
    return !holderName.empty() && !vehicleInfo.empty();
}

string ParkingPermit::getRejectionReason() const {
    return rejectionReason;
}

bool ParkingPermit::isApplicationSubmitted() const {
    return applicationSubmitted;
}

// RegularPermit

RegularPermit::RegularPermit(string id, string year)
    : ParkingPermit(id), renewalRequest(false) {

    academicYear = year;
}

time_t RegularPermit::calculateExpiry() {
    const time_t start = issueDate == 0 ? time(nullptr) : issueDate;
    return start + (365 * 24 * 60 * 60);
}

void RegularPermit::renew(string nextYear) {
    requestedAcademicYear = nextYear;
    renewalRequest = true;
    status = PermitStatus::PENDING;
    qrCode = "";
    applicationDate = time(nullptr);
    rejectionReason.clear();
}

bool RegularPermit::isRenewalRequest() const { return renewalRequest; }
string RegularPermit::getRequestedAcademicYear() const { return requestedAcademicYear; }
void RegularPermit::restoreRenewalRequest(bool isRenewal, const string& nextYear) {
    renewalRequest = isRenewal;
    requestedAcademicYear = nextYear;
}
void RegularPermit::completeRenewal() {
    if (renewalRequest) {
        academicYear = requestedAcademicYear;
        requestedAcademicYear.clear();
        renewalRequest = false;
    }
}

// VisitorPermit

VisitorPermit::VisitorPermit(string id, time_t date)
    : ParkingPermit(id) {

    visitDate = date;
    validityPeriod = 24;
}

time_t VisitorPermit::calculateExpiry() {
    return visitDate + (validityPeriod * 60 * 60);
}

bool VisitorPermit::isValid(time_t now) const {
    return status == PermitStatus::APPROVED &&
           now <= expiryDate;
}

bool VisitorPermit::isOverstaying(time_t now) const {
    return status == PermitStatus::APPROVED &&
           now > expiryDate;
}

time_t ParkingPermit::getApplicationDate() const {
    return applicationDate;
}

time_t ParkingPermit::getIssueDate() const {
    return issueDate;
}

void ParkingPermit::restoreState(PermitStatus savedStatus,
                                 time_t savedApplicationDate,
                                 time_t savedIssueDate,
                                 time_t savedExpiryDate,
                                 string savedQrCode,
                                 string savedRejectionReason,
                                 string savedOwnerId,
                                 string savedPlate,
                                 string savedZoneId,
                                 bool savedSubmitted) {
    status = savedStatus;
    applicationDate = savedApplicationDate;
    issueDate = savedIssueDate;
    expiryDate = savedExpiryDate;
    qrCode = savedQrCode;
    rejectionReason = savedRejectionReason;
    ownerId = savedOwnerId;
    plateNumber = savedPlate;
    zoneId = savedZoneId;
    applicationSubmitted = savedSubmitted;
    if (status == PermitStatus::APPROVED && qrCode.empty()) {
        generateQRCode();
    } else if (status == PermitStatus::APPROVED) {
        // Only the image is redrawn when it is missing; the QR text (and so
        // every code already shown to the user) stays exactly the same.
        namespace fs = std::filesystem;
        if (!fs::exists(getQRCodeImagePath())) renderQRImage(false);
    }
}

string RegularPermit::getPermitType() const {
    return "REGULAR";
}

string RegularPermit::getAcademicYear() const {
    return academicYear;
}

string VisitorPermit::getPermitType() const {
    return "VISITOR";
}

time_t VisitorPermit::getVisitDate() const {
    return visitDate;
}
