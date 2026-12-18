// End-to-end workflow tests. These scenarios are NOT part of the Section 10
// acceptance plan (see AcceptanceTests.cpp for those); they protect behaviour
// the prototype adds on top of it.
#include <cstdio>
#include <ctime>
#include <gtest/gtest.h>
#include "TestSystem.h"
#include "QrSigner.h"
#include "ViewHelpers.h"

// Student gets a permit and the gate accepts the QR code:
// register -> vehicle approved -> permit approved (zone assigned) -> scan.
TEST(WorkflowTests, StudentPermitFlowEndsWithAccessGranted) {
    TestSystem s;

    ASSERT_TRUE(s.users.addUser(unique_ptr<User>(
        new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057"))));
    User* sara = s.users.findUserById("U1");
    ASSERT_NE(sara, nullptr);

    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31"),
              RegisterResult::OK);
    Vehicle* car = s.vehicles.findByPlate("ABC123");
    ASSERT_NE(car, nullptr);
    EXPECT_EQ(car->getStatus(), RegistrationStatus::PENDING);

    string permitId;
    EXPECT_NE(s.permits.applyForRegularPermit(*sara, *car, "2026/2027", permitId),
              PermitApplyResult::OK);                       // vehicle not approved yet

    car->approve();
    ASSERT_EQ(s.permits.applyForRegularPermit(*sara, *car, "2026/2027", permitId),
              PermitApplyResult::OK);
    ASSERT_TRUE(s.permits.assignZone(permitId, "Z-STUDENT"));
    ASSERT_TRUE(s.permits.approvePermit(permitId));

    ParkingPermit* permit = s.permits.findPermitById(permitId);
    ASSERT_NE(permit, nullptr);
    EXPECT_EQ(permit->getStatus(), PermitStatus::APPROVED);
    EXPECT_FALSE(permit->getQRCode().empty());

    ParkingPermit* scanned = s.access.retrieveUserAndPermit(permit->getQRCode());
    ASSERT_EQ(scanned, permit);
    EXPECT_EQ(s.access.displayVerificationResult(
                  s.access.verifyPermit(scanned, time(nullptr))),
              "Access Granted");
}

// The gate refuses a permit the administrator has not approved yet.
TEST(WorkflowTests, GateDeniesPermitThatIsStillPending) {
    TestSystem s;

    s.users.addUser(unique_ptr<User>(
        new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057")));
    User* sara = s.users.findUserById("U1");
    s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31");
    s.vehicles.findByPlate("ABC123")->approve();

    string permitId;
    ASSERT_EQ(s.permits.applyForRegularPermit(*sara, *s.vehicles.findByPlate("ABC123"),
                                              "2026/2027", permitId),
              PermitApplyResult::OK);

    ParkingPermit* pending = s.permits.findPermitById(permitId);
    ASSERT_NE(pending, nullptr);
    EXPECT_FALSE(s.access.verifyPermit(pending, time(nullptr)));
}

// Violation -> administrator confirms -> one fine is issued and can be paid.
TEST(WorkflowTests, ConfirmedViolationProducesOneFineThatCanBePaid) {
    TestSystem s;

    s.users.addUser(unique_ptr<User>(
        new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057")));
    s.vehicles.registerVehicle(*s.users.findUserById("U1"), "L1", "ABC123",
                               "Toyota", "White", "2099-12-31");

    Violation* v = s.violations.addViolation("ABC123", ViolationType::WRONG_ZONE,
                                             "Parked in staff zone");
    ASSERT_NE(v, nullptr);
    string violationId = v->getViolationId();
    EXPECT_EQ(v->getStatus(), ViolationStatus::RECORDED);
    EXPECT_EQ(s.violations.processFine(violationId), nullptr);   // not confirmed yet

    ASSERT_TRUE(s.violations.reviewViolation(violationId, true));
    Fine* fine = s.violations.processFine(violationId);
    ASSERT_NE(fine, nullptr);
    EXPECT_DOUBLE_EQ(fine->getAmount(), s.policy.getFineAmount(ViolationType::WRONG_ZONE));
    EXPECT_EQ(fine->getPaymentStatus(), PaymentStatus::UNPAID);
    EXPECT_EQ(s.violations.processFine(violationId), nullptr);   // never a second fine

    vector<Fine> fines = s.violations.getFinesByUser("U1");
    ASSERT_EQ(fines.size(), 1u);
    ASSERT_TRUE(s.violations.updateFinePaymentStatus(fines[0].getFineId(), PaymentStatus::PAID));
    EXPECT_EQ(s.violations.getFinesByUser("U1")[0].getPaymentStatus(), PaymentStatus::PAID);
}

// Staff create their own accounts; the accounts survive a restart.
TEST(WorkflowTests, StaffSelfRegistrationIsSavedAndLoginWorksAfterRestart) {
    const std::string file = "workflow_staff_data.json";
    std::remove(file.c_str());

    {
        TestSystem first(file);
        EXPECT_TRUE(first.staff.getAllStaff().empty());

        EXPECT_EQ(first.staff.registerStaff(StaffRole::PARKING_ADMIN, "A1", "Omar Ali Hassan",
                  "omar@campus.edu", "Secret@1", "01000000001", "654321"), StaffRegisterResult::OK);
        EXPECT_EQ(first.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
                  "hany@campus.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::OK);
        ASSERT_TRUE(first.storage.save());
    }

    {
        TestSystem second(file);
        ASSERT_TRUE(second.storage.load());

        ParkingAdministrator* admin =
            second.staff.loginParkingAdministrator("omar@campus.edu", "Secret@1");
        ASSERT_NE(admin, nullptr);
        EXPECT_TRUE(admin->verify2FA("654321"));
        EXPECT_FALSE(admin->verify2FA("123456"));

        EXPECT_NE(second.staff.loginSecurityPersonnel("hany@campus.edu", "Secret@3"), nullptr);
        EXPECT_EQ(second.staff.loginParkingAdministrator("omar@campus.edu", "wrong"), nullptr);
    }

    std::remove(file.c_str());
}

// One e-mail can belong to only one account (user OR staff).
TEST(WorkflowTests, SameEmailCannotBeUsedByUserAndStaff) {
    TestSystem s;

    ASSERT_EQ(s.staff.registerStaff(StaffRole::PARKING_ADMIN, "A1", "Omar Ali Hassan",
              "shared@campus.edu", "Secret@1", "01000000001", "654321"), StaffRegisterResult::OK);
    EXPECT_FALSE(s.users.addUser(unique_ptr<User>(
        new Student("U1", "Sara", "shared@campus.edu", "Secret@1", "20256057"))));

    ASSERT_TRUE(s.users.addUser(unique_ptr<User>(
        new Student("U2", "Mona", "mona@cu.edu", "pw2", "20256058"))));
    EXPECT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "mona@cu.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::DUPLICATE_EMAIL);

    // The registration form reports the same clash with a message.
    RegistrationData form;
    form.userId = "U3";
    form.name = "Sara Ahmed Ali";
    form.nationalId = "29901011234567";
    form.universityId = "1";
    form.email = "shared@campus.edu";
    form.phone = "01012345678";
    form.password = "Pw@1234";
    RegistrationResult result = s.users.registerAccount(form);
    EXPECT_FALSE(result.success);
}

TEST(RenewalWorkflow, RegularPermitRenewalWaitsForAdminAndPersistsRequest) {
    const string file = "renewal_workflow_test.json";
    std::remove(file.c_str());
    string permitId, oldQr;
    {
        TestSystem s(file);
        s.users.addUser(unique_ptr<User>(new Student("U1", "Sara", "sara@cu.edu", "pw", "20256057")));
        User* owner = s.users.findUserById("U1");
        ASSERT_NE(owner, nullptr);
        ASSERT_EQ(s.vehicles.registerVehicle(*owner, "L1", "ABC123", "Toyota", "White", "2099-12-31"), RegisterResult::OK);
        Vehicle* vehicle = s.vehicles.findByPlate("ABC123");
        ASSERT_NE(vehicle, nullptr);
        vehicle->approve();
        ASSERT_EQ(s.permits.applyForRegularPermit(*owner, *vehicle, "2025/2026", permitId), PermitApplyResult::OK);
        ASSERT_TRUE(s.permits.assignZone(permitId, "Z-STUDENT"));
        ASSERT_TRUE(s.permits.approvePermit(permitId));
        ParkingPermit* p = s.permits.findPermitById(permitId);
        ASSERT_NE(p, nullptr);
        oldQr = p->getQRCode();
        p->restoreState(PermitStatus::APPROVED, p->getApplicationDate(), p->getIssueDate(),
                        time(nullptr) - 86400, oldQr, "", "U1", "ABC123", "Z-STUDENT", true);
        ASSERT_TRUE(s.permits.renewPermit(permitId, "U1", "2026/2027"));
        RegularPermit* renewal = dynamic_cast<RegularPermit*>(p);
        ASSERT_NE(renewal, nullptr);
        EXPECT_TRUE(renewal->isRenewalRequest());
        EXPECT_EQ(renewal->getRequestedAcademicYear(), "2026/2027");
        EXPECT_EQ(p->getStatus(), PermitStatus::PENDING);
        EXPECT_TRUE(p->getQRCode().empty());
        EXPECT_EQ(p->getPermitId(), permitId);
        EXPECT_EQ(p->getOwnerId(), "U1");
        ASSERT_TRUE(s.storage.save());
    }
    {
        TestSystem s(file);
        ASSERT_TRUE(s.storage.load());
        ParkingPermit* p = s.permits.findPermitById(permitId);
        ASSERT_NE(p, nullptr);
        RegularPermit* renewal = dynamic_cast<RegularPermit*>(p);
        ASSERT_NE(renewal, nullptr);
        EXPECT_TRUE(renewal->isRenewalRequest());
        EXPECT_EQ(renewal->getRequestedAcademicYear(), "2026/2027");
        EXPECT_TRUE(p->getQRCode().empty());
        ASSERT_TRUE(s.permits.approvePermit(permitId));
        EXPECT_EQ(p->getStatus(), PermitStatus::APPROVED);
        EXPECT_EQ(renewal->getAcademicYear(), "2026/2027");
        EXPECT_FALSE(renewal->isRenewalRequest());
        EXPECT_FALSE(p->getQRCode().empty());
        EXPECT_NE(p->getQRCode(), oldQr);
        EXPECT_TRUE(qrsign::verifyPayload(p->getQRCode()));
        EXPECT_EQ(s.access.retrieveUserAndPermit(oldQr), nullptr);
        EXPECT_EQ(s.access.retrieveUserAndPermit(p->getQRCode()), p);
    }
    std::remove(file.c_str());
}

// The administrator's permit list shows the useful facts once and never
// prints the QR text or the QR image path.
TEST(WorkflowTests, AdminPermitListIsCompactAndHasNoQrText) {
    TestSystem s;
    ASSERT_TRUE(s.users.addUser(unique_ptr<User>(
        new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057"))));
    User* sara = s.users.findUserById("U1");
    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31"),
              RegisterResult::OK);
    Vehicle* car = s.vehicles.findByPlate("ABC123");
    car->approve();
    string permitId;
    ASSERT_EQ(s.permits.applyForRegularPermit(*sara, *car, "2026/2027", permitId), PermitApplyResult::OK);
    ASSERT_TRUE(s.permits.assignZone(permitId, "Z-STUDENT"));
    ASSERT_TRUE(s.permits.approvePermit(permitId));

    ParkingPermit* permit = s.permits.findPermitById(permitId);
    ASSERT_NE(permit, nullptr);
    string card = ui::permitAdminCard(*permit, "Student Zone", "Sara (U1, STUDENT)", time(nullptr));

    EXPECT_NE(card.find("[" + permitId + "] Regular - APPROVED"), string::npos);
    EXPECT_NE(card.find("Owner   : Sara (U1, STUDENT)"), string::npos);
    EXPECT_NE(card.find("Vehicle : ABC123"), string::npos);
    EXPECT_NE(card.find("Zone    : Student Zone"), string::npos);
    EXPECT_NE(card.find("Valid   :"), string::npos);
    EXPECT_EQ(card.find("QR"), string::npos);                 // no QR text / image path
    EXPECT_EQ(card.find("SIG="), string::npos);               // no signature
    EXPECT_EQ(card.find("SMART CAMPUS PARKING PERMIT"), string::npos);
    std::remove("test_data.json");
}
