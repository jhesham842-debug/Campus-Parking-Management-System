// Persistence tests (GoogleTest): save a full system, load it into brand-new
// objects and compare everything.
#include <cstdio>
#include <gtest/gtest.h>
#include "TestSystem.h"

using System = TestSystem;

#define CHECK(condition) EXPECT_TRUE(condition)

TEST(PersistenceTests, FullSystemSurvivesSaveAndLoad) {

    const string file = "check_data.json";
    std::remove(file.c_str());
    string savedQr1;   // the signed QR text of P1 must come back unchanged

    // ---------- first run: create data of every kind, then save ----------
    {
        System s(file);
        CHECK(!s.storage.load());   // no file yet

        s.users.addUser(unique_ptr<User>(new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057")));
        s.users.addUser(unique_ptr<User>(new UniversityStaff("U2", "Lina", "lina@cu.edu", "pw2", "ST9", "CS")));
        s.users.addUser(unique_ptr<User>(new Visitor("U3", "Jana", "jana@mail.com", "pw3", "Meeting", "ACME")));
        s.users.findUserById("U1")->setPhone("0100");
        s.users.findUserById("U3")->setAccountStatus(false);

        User* sara = s.users.findUserById("U1");
        User* jana = s.users.findUserById("U3");
        s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota, \"Corolla\"", "White", "2099-12-31");
        s.vehicles.registerVehicle(*sara, "L2", "XYZ789", "Kia", "Red", "2099-12-31");
        s.vehicles.registerVehicle(*jana, "L3", "VIS001", "Fiat", "Blue", "2099-12-31");
        s.vehicles.findByPlate("ABC123")->approve();
        s.vehicles.findByPlate("XYZ789")->reject("Plate does not match the license");
        s.vehicles.findByPlate("VIS001")->approve();

        string id1, id2;
        CHECK(s.permits.applyForRegularPermit(*sara, *s.vehicles.findByPlate("ABC123"), "2026/2027", id1) == PermitApplyResult::OK);
        s.permits.assignZone(id1, "Z-STUDENT");
        CHECK(s.permits.approvePermit(id1));
        savedQr1 = s.permits.findPermitById(id1)->getQRCode();
        CHECK(savedQr1.rfind("SMART CAMPUS PARKING PERMIT", 0) == 0);
        CHECK(savedQr1.find("Owner: Sara") != string::npos);
        CHECK(s.permits.applyForVisitorPermit(*jana, *s.vehicles.findByPlate("VIS001"), time(nullptr), id2) == PermitApplyResult::OK);

        Violation* v1 = s.violations.addViolation("ABC123", ViolationType::WRONG_ZONE, "Parked in staff zone");
        s.violations.reviewViolation(v1->getViolationId(), true);
        Fine* f = s.violations.processFine(v1->getViolationId());
        CHECK(f != nullptr);
        s.violations.updateFinePaymentStatus(f->getFineId(), PaymentStatus::PAID);
        s.violations.addViolation("XYZ789", ViolationType::OVERSTAY, "Overstayed");

        string c1 = s.complaints.submitComplaint("U1", "Gate", "The gate was closed");
        s.complaints.reviewComplaint(c1, ComplaintStatus::IN_REVIEW, "We are checking");

        s.parking.updateSpaceStatus("Z-STUDENT", "ST-02", SpaceStatus::OCCUPIED);

        // staff accounts are created through registration (nothing hard-coded)
        CHECK(s.staff.getAllStaff().empty());
        CHECK(s.staff.registerStaff(StaffRole::PARKING_ADMIN, "A1", "Omar Ali Hassan", "omar@campus.edu", "Secret@1", "01000000001", "654321") == StaffRegisterResult::OK);
        CHECK(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan", "hany@campus.edu", "Secret@3", "01200000001", "") == StaffRegisterResult::OK);
        CHECK(s.staff.registerStaff(StaffRole::SECURITY, "S2", "Xavier Ali Hassan", "omar@campus.edu", "Secret@3", "01500000001", "") == StaffRegisterResult::DUPLICATE_EMAIL);
        CHECK(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Xavier Ali Hassan", "x@campus.edu", "Secret@3", "01500000001", "") == StaffRegisterResult::DUPLICATE_ID);
        CHECK(s.staff.registerStaff(StaffRole::SECURITY, "S3", "Xavier Ali Hassan", "x@campus.edu", "123", "01500000001", "") == StaffRegisterResult::WEAK_PASSWORD);
        CHECK(s.staff.getAllStaff().size() == 2);

        CHECK(s.storage.save());
    }

    // ---------- second run: brand new objects, load, compare ----------
    {
        System s(file);
        CHECK(s.storage.load());

        // staff accounts were saved and come back; passwords / 2FA still work
        CHECK(s.staff.getAllStaff().size() == 2);
        ParkingAdministrator* omar = s.staff.loginParkingAdministrator("omar@campus.edu", "Secret@1");
        CHECK(omar != nullptr && omar->verify2FA("654321") && !omar->verify2FA("123456"));
        CHECK(s.staff.loginParkingAdministrator("omar@campus.edu", "wrong") == nullptr);
        CHECK(s.staff.loginSecurityPersonnel("hany@campus.edu", "Secret@3") != nullptr);
        CHECK(s.staff.countByRole(StaffRole::SECURITY) == 1);

        CHECK(s.users.getAllUsers().size() == 3);
        CHECK(s.users.loginUser("sara@cu.edu", "pw1"));
        CHECK(!s.users.loginUser("jana@mail.com", "pw3"));   // suspended account stays suspended
        CHECK(s.users.findUserById("U1")->getPhone() == "0100");
        CHECK(s.users.findUserById("U1")->getRole() == "Student");
        CHECK(s.users.findUserById("U2")->getRole() == "University Staff");
        CHECK(s.users.findUserById("U3")->getCategory() == UserCategory::VISITOR);

        CHECK(s.vehicles.getAllVehicles().size() == 3);
        Vehicle* abc = s.vehicles.findByPlate("ABC123");
        CHECK(abc != nullptr && abc->getStatus() == RegistrationStatus::APPROVED);
        CHECK(abc->getModel() == "Toyota, \"Corolla\"");      // commas and quotes survive
        CHECK(abc->getOwnerId() == "U1");
        CHECK(s.vehicles.findByPlate("XYZ789")->getStatus() == RegistrationStatus::REJECTED);
        CHECK(s.vehicles.findByPlate("XYZ789")->getRejectionReason() == "Plate does not match the license");

        CHECK(s.permits.getAllPermits().size() == 2);
        ParkingPermit* p1 = s.permits.findPermitById("P1");
        CHECK(p1 != nullptr && p1->getStatus() == PermitStatus::APPROVED);
        CHECK(p1->getQRCode() == savedQr1);
        CHECK(p1->getHolderName() == "Sara" && p1->getVehicleInfo() == "Toyota, \"Corolla\" (White)");
        CHECK(p1->getZoneId() == "Z-STUDENT");
        CHECK(p1->isValid(time(nullptr)));
        CHECK(dynamic_cast<RegularPermit*>(p1) != nullptr);
        ParkingPermit* p2 = s.permits.findPermitById("VP2");
        CHECK(p2 != nullptr && p2->getStatus() == PermitStatus::PENDING);
        CHECK(dynamic_cast<VisitorPermit*>(p2) != nullptr);

        CHECK(s.violations.getAllViolations().size() == 2);
        CHECK(s.violations.findViolationById("V1")->getStatus() == ViolationStatus::CONFIRMED);
        CHECK(s.violations.findViolationById("V2")->getStatus() == ViolationStatus::RECORDED);
        CHECK(s.violations.getAllFines().size() == 1);
        CHECK(s.violations.getFinesByUser("U1")[0].getPaymentStatus() == PaymentStatus::PAID);
        CHECK(s.violations.getFinesByUser("U1")[0].getAmount() == 100);
        CHECK(s.violations.processFine("V1") == nullptr);      // no second fine for the same violation

        CHECK(s.complaints.getAllComplaints().size() == 1);
        Complaint* c = s.complaints.findComplaintById("C1");
        CHECK(c != nullptr && c->getStatus() == ComplaintStatus::IN_REVIEW);
        CHECK(c->getAdminResponse() == "We are checking");

        CHECK(s.parking.findZone("Z-STUDENT")->getAvailableSpaces() == 1);

        // counters continue, so new IDs never repeat old ones
        string newPermit;
        CHECK(s.permits.applyForRegularPermit(*s.users.findUserById("U2"), *s.vehicles.findByPlate("ABC123"), "2026/2027", newPermit) != PermitApplyResult::OK
              || newPermit == "P3");
        CHECK(s.violations.addViolation("ABC123", ViolationType::NO_PERMIT, "x")->getViolationId() == "V3");
        CHECK(s.complaints.submitComplaint("U1", "S", "D") == "C2");
    }

    std::remove(file.c_str());
}

TEST(PersistenceTests, DamagedFileIsKeptAsBackupAndSystemStartsEmpty) {
    const string file = "check_data.json";
    std::remove(file.c_str());

    {
        FILE* bad = fopen(file.c_str(), "w");
        fputs("{ this is not json", bad);
        fclose(bad);

        System s(file);
        CHECK(!s.storage.load());
        CHECK(s.users.getAllUsers().empty());
        FILE* backup = fopen((file + ".corrupt").c_str(), "r");
        CHECK(backup != nullptr);
        if (backup) fclose(backup);
    }

    std::remove(file.c_str());
    std::remove((file + ".corrupt").c_str());
}
