#ifndef PERMIT_H
#define PERMIT_H

#include <iostream>
#include <string>
#include <ctime>
#include "Enums.h"
#include "Vehicle.h"

using namespace std;

class ParkingPermit {
protected:
    string permitId;
    time_t applicationDate;
    time_t issueDate;
    time_t expiryDate;
    PermitStatus status;
    string qrCode;
    string rejectionReason;
    string ownerId;
    string plateNumber;
    string zoneId;
    string holderName;     // owner name shown on the QR card
    string vehicleInfo;    // e.g. "Toyota Corolla (White)" shown on the QR card
    bool applicationSubmitted;

public:
    ParkingPermit(string id);
    virtual ~ParkingPermit() = default;

    bool submitApplication(Vehicle& v);
    virtual void approve();
    void reject(string reason);

    virtual time_t calculateExpiry() = 0;
    virtual bool isValid(time_t now) const;

    void assignZone(string zone);

    // Builds the signed, readable QR text (see QrSigner.h) and draws its image.
    string generateQRCode();
    // Draws QR_Codes/<id>.svg from the current QR text; optionally prints the
    // QR in the console. Returns 0 on success. Does not change the QR text.
    int renderQRImage(bool printToConsole) const;
    // Replaces an old-style (link) QR of an approved permit with a signed one.
    bool upgradeQRCode();
    string getPermitDetails() const;
    PermitStatus getStatus() const;
    string getQRCode() const;
    string getQRCodeImagePath() const;
    string getPermitId() const;
    string getOwnerId() const;
    string getPlateNumber() const;
    string getZoneId() const;
    string getRejectionReason() const;

    // Owner and vehicle text printed on the QR card (no sensitive data).
    void setHolderDetails(const string& ownerName, const string& vehicleDescription);
    string getHolderName() const;
    string getVehicleInfo() const;
    bool hasHolderDetails() const;

    time_t getExpiryDate() const;
    time_t getApplicationDate() const;
    time_t getIssueDate() const;
    bool isApplicationSubmitted() const;

    virtual string getPermitType() const = 0;

    // Used by the storage layer to bring a saved permit back as it was.
    void restoreState(PermitStatus savedStatus, time_t savedApplicationDate,
                      time_t savedIssueDate, time_t savedExpiryDate,
                      string savedQrCode, string savedRejectionReason,
                      string savedOwnerId, string savedPlate,
                      string savedZoneId, bool savedSubmitted);

};

class RegularPermit : public ParkingPermit {
private:
    string academicYear;
    bool renewalRequest;
    string requestedAcademicYear;

public:
    RegularPermit(string id, string year);

    time_t calculateExpiry() override;
    void renew(string nextYear);
    bool isRenewalRequest() const;
    string getRequestedAcademicYear() const;
    void restoreRenewalRequest(bool isRenewal, const string& nextYear);
    void completeRenewal();

    string getPermitType() const override;
    string getAcademicYear() const;
};

class VisitorPermit : public ParkingPermit {
private:
    time_t visitDate;
    int validityPeriod;

public:
    VisitorPermit(string id, time_t date);

    time_t calculateExpiry() override;
    string getPermitType() const override;
    time_t getVisitDate() const;
    bool isValid(time_t now) const override;
    bool isOverstaying(time_t now) const;
};

#endif
