// Acceptance tests (GoogleTest) taken from Section 10 of the project
// document (Acceptance Test Plan). Test suite names carry the Section 10 ID,
// so each result can be traced back to the plan:
//
//   TC-01 (FR-01)  User Registration
//   TC-05 (FR-05)  Vehicle Registration
//   TC-09 (FR-09)  Submit Permit Parking Application
//   TC-17 (FR-17)  Display Live Parking Availability
//   TC-25 (FR-25)  Scan User QR Code
//
// The tests use the same managers and message texts as the console views.
#include <ctime>
#include <string>
#include <gtest/gtest.h>
#include "TestSystem.h"
#include "Messages.h"

using std::string;
using std::vector;

namespace {

bool contains(const vector<string>& list, const string& text) {
    for (const string& item : list) {
        if (item == text) return true;
    }
    return false;
}

bool containsText(const string& whole, const string& part) {
    return whole.find(part) != string::npos;
}

RegistrationData studentForm() {
    RegistrationData d;
    d.category = UserCategory::STUDENT;
    d.userId = "U1";
    d.name = "Sara Ahmed Ali";
    d.nationalId = "29901011234567";
    d.universityId = "20256057";
    d.email = "sara@cu.edu";
    d.phone = "01012345678";
    d.password = "Pw@1234";
    return d;
}

// A second person: nothing may repeat between two accounts, so every
// identifying field is different from studentForm().
RegistrationData secondStudentForm() {
    RegistrationData d = studentForm();
    d.userId = "U2";
    d.name = "Mona Said Fathy";
    d.nationalId = "30001011234567";
    d.universityId = "20256058";
    d.email = "mona@cu.edu";
    d.phone = "01111111111";
    d.password = "Other@123";
    return d;
}

// A registered student whose vehicle ABC123 is registered and approved.
User* studentWithApprovedVehicle(TestSystem& s) {
    s.users.registerAccount(studentForm());
    User* sara = s.users.findUserById("U1");
    s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31");
    s.vehicles.findByPlate("ABC123")->approve();
    return sara;
}

} // namespace

// ============================================================== TC-01
// Verify that a new user (student, staff or visitor) can register, and that
// the system validates all required fields before accepting the registration.

TEST(TC01_UserRegistration, StudentStaffAndVisitorRegisterWithCompleteInformation) {
    TestSystem s;

    // Student
    RegistrationResult student = s.users.registerAccount(studentForm());
    EXPECT_TRUE(student.success);
    EXPECT_TRUE(student.missingFields.empty());
    ASSERT_EQ(student.messages.size(), 1u);
    EXPECT_TRUE(containsText(student.messages[0], "Registration completed successfully"));

    // University staff
    RegistrationData staffForm;
    staffForm.category = UserCategory::STAFF;
    staffForm.userId = "U2";
    staffForm.name = "Mona Hassan Ali";
    staffForm.nationalId = "29801011234567";
    staffForm.universityId = "ST-4411";
    staffForm.department = "Computer Science";
    staffForm.email = "mona@cu.edu";
    staffForm.phone = "01098765432";
    staffForm.password = "Pw@5678";
    EXPECT_TRUE(s.users.registerAccount(staffForm).success);

    // Visitor (has no university ID)
    RegistrationData visitorForm;
    visitorForm.category = UserCategory::VISITOR;
    visitorForm.userId = "U3";
    visitorForm.name = "Omar Visitor Ali";
    visitorForm.nationalId = "29701011234567";
    visitorForm.email = "omar@mail.com";
    visitorForm.phone = "01122334455";
    visitorForm.password = "Pw@9012";
    visitorForm.visitPurpose = "Meeting";
    visitorForm.organization = "ACME";
    EXPECT_TRUE(s.users.registerAccount(visitorForm).success);

    EXPECT_EQ(s.users.getAllUsers().size(), 3u);
}

TEST(TC01_UserRegistration, EnteredInformationIsAssociatedWithTheNewAccount) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(studentForm()).success);

    User* sara = s.users.findUserByEmail("sara@cu.edu");
    ASSERT_NE(sara, nullptr);
    EXPECT_EQ(sara->getUserId(), "U1");
    EXPECT_EQ(sara->getName(), "Sara Ahmed Ali");
    EXPECT_EQ(sara->getPhone(), "01012345678");
    EXPECT_EQ(sara->getCategory(), UserCategory::STUDENT);

    Student* asStudent = dynamic_cast<Student*>(sara);
    ASSERT_NE(asStudent, nullptr);
    EXPECT_EQ(asStudent->getStudentId(), "20256057");

    // The new account can log in with the registered credentials.
    EXPECT_TRUE(s.users.loginUser("sara@cu.edu", "Pw@1234"));
}

TEST(TC01_UserRegistration, MissingEmailIsRejectedAndTheFieldIsNamed) {
    TestSystem s;
    RegistrationData form = studentForm();
    form.email = "";

    RegistrationResult result = s.users.registerAccount(form);

    EXPECT_FALSE(result.success);
    ASSERT_EQ(result.missingFields.size(), 1u);
    EXPECT_EQ(result.missingFields[0], "Email");
    EXPECT_TRUE(contains(result.messages, "Email is required."));

    // No registration record is created.
    EXPECT_TRUE(s.users.getAllUsers().empty());
    EXPECT_EQ(s.users.findUserById("U1"), nullptr);
}

TEST(TC01_UserRegistration, EveryRequiredFieldIsCheckedAndAllMissingOnesAreListed) {
    struct Case { const char* label; void (*clear)(RegistrationData&); };
    const Case cases[] = {
        {"User ID",       [](RegistrationData& d) { d.userId = ""; }},
        {"Full name",     [](RegistrationData& d) { d.name = ""; }},
        {"University ID", [](RegistrationData& d) { d.universityId = ""; }},
        {"Email",         [](RegistrationData& d) { d.email = ""; }},
        {"Phone number",  [](RegistrationData& d) { d.phone = ""; }},
        {"Password",      [](RegistrationData& d) { d.password = ""; }},
    };

    for (const Case& c : cases) {
        TestSystem s;
        RegistrationData form = studentForm();
        c.clear(form);

        RegistrationResult result = s.users.registerAccount(form);

        EXPECT_FALSE(result.success) << c.label;
        EXPECT_TRUE(contains(result.missingFields, c.label)) << c.label;
        EXPECT_TRUE(contains(result.messages, string(c.label) + " is required.")) << c.label;
        EXPECT_TRUE(s.users.getAllUsers().empty()) << c.label;
    }

    // Several fields missing at once: all of them are reported.
    TestSystem s;
    RegistrationData form = studentForm();
    form.name = "";
    form.phone = "";
    form.universityId = "";
    RegistrationResult result = s.users.registerAccount(form);
    EXPECT_FALSE(result.success);
    EXPECT_EQ(result.missingFields.size(), 3u);
    EXPECT_TRUE(contains(result.missingFields, "Full name"));
    EXPECT_TRUE(contains(result.missingFields, "University ID"));
    EXPECT_TRUE(contains(result.missingFields, "Phone number"));
}

TEST(TC01_UserRegistration, InvalidOrDuplicateInformationIsRejectedWithMessages) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(studentForm()).success);

    RegistrationData badEmail = studentForm();
    badEmail.userId = "U2";
    badEmail.email = "not-an-email";
    RegistrationResult r1 = s.users.registerAccount(badEmail);
    EXPECT_FALSE(r1.success);
    EXPECT_TRUE(containsText(r1.messages[0], "Email format is invalid"));

    RegistrationData badPhone = studentForm();
    badPhone.userId = "U3";
    badPhone.email = "other@cu.edu";
    badPhone.name = "Mona Said Fathy";            // everything else is new, so only
    badPhone.nationalId = "30001011234567";       // the phone number is wrong
    badPhone.universityId = "20256058";
    badPhone.password = "Other@123";
    badPhone.phone = "12ab";
    RegistrationResult r2 = s.users.registerAccount(badPhone);
    EXPECT_FALSE(r2.success);
    EXPECT_TRUE(containsText(r2.messages[0], "Phone number must contain"));

    RegistrationData sameEmail = studentForm();
    sameEmail.userId = "U4";                       // new ID, e-mail already used
    RegistrationResult r3 = s.users.registerAccount(sameEmail);
    EXPECT_FALSE(r3.success);
    EXPECT_TRUE(contains(r3.messages, "This email is already registered."));

    EXPECT_EQ(s.users.getAllUsers().size(), 1u);   // only the first account exists
}

// ============================================================== TC-05
// Verify that registered users can register up to two vehicles and that the
// system validates the required vehicle information.
// (The vehicle license image part of TC-05 is not part of this prototype.)

TEST(TC05_VehicleRegistration, UserCanRegisterUpToTwoVehiclesWithCompleteInformation) {
    TestSystem s;
    s.users.registerAccount(studentForm());
    User* sara = s.users.findUserById("U1");

    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31"),
              RegisterResult::OK);
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "L2", "XYZ789", "Kia", "Red", "2099-12-31"),
              RegisterResult::OK);

    EXPECT_EQ(s.vehicles.getVehiclesByOwner("U1").size(), 2u);
    EXPECT_NE(s.vehicles.findByPlate("ABC123"), nullptr);
    EXPECT_NE(s.vehicles.findByPlate("XYZ789"), nullptr);
    EXPECT_EQ(feedback::vehicleRegistration(RegisterResult::OK, 2, {}),
              "Vehicle submitted. Waiting for administrator approval.");
}

TEST(TC05_VehicleRegistration, MissingRequiredInformationIsRejectedWithValidationMessage) {
    struct Case { const char* label; string lic, plate, model, color; };
    const Case cases[] = {
        {"Vehicle license number", "",   "ABC123", "Toyota", "White"},
        {"Plate number",           "L1", "",       "Toyota", "White"},
        {"Vehicle model",          "L1", "ABC123", "",       "White"},
        {"Vehicle color",          "L1", "ABC123", "Toyota", ""},
    };

    for (const Case& c : cases) {
        TestSystem s;
        s.users.registerAccount(studentForm());
        User* sara = s.users.findUserById("U1");

        RegisterResult result =
            s.vehicles.registerVehicle(*sara, c.lic, c.plate, c.model, c.color, "2099-12-31");
        vector<string> missing =
            VehicleManager::findMissingFields(c.lic, c.plate, c.model, c.color);

        EXPECT_EQ(result, RegisterResult::INVALID_DATA) << c.label;
        ASSERT_EQ(missing.size(), 1u) << c.label;
        EXPECT_EQ(missing[0], c.label);
        EXPECT_TRUE(containsText(feedback::vehicleRegistration(result, 2, missing), c.label));
        EXPECT_TRUE(s.vehicles.getVehiclesByOwner("U1").empty()) << c.label;
    }
}

TEST(TC05_VehicleRegistration, ThirdVehicleIsRejectedWithMaximumLimitMessage) {
    TestSystem s;
    s.users.registerAccount(studentForm());
    User* sara = s.users.findUserById("U1");
    s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31");
    s.vehicles.registerVehicle(*sara, "L2", "XYZ789", "Kia", "Red", "2099-12-31");

    RegisterResult result =
        s.vehicles.registerVehicle(*sara, "L3", "THR333", "Fiat", "Blue", "2099-12-31");

    EXPECT_EQ(result, RegisterResult::LIMIT_REACHED);
    EXPECT_TRUE(containsText(feedback::vehicleRegistration(result, sara->getMaxVehicles(), {}),
                             "Maximum limit reached"));
    EXPECT_EQ(s.vehicles.getVehiclesByOwner("U1").size(), 2u);   // no third record
    EXPECT_EQ(s.vehicles.findByPlate("THR333"), nullptr);
}

TEST(TC05_VehicleRegistration, DuplicatePlateIsRejectedAndNoRecordIsCreated) {
    TestSystem s;
    s.users.registerAccount(studentForm());
    ASSERT_TRUE(s.users.registerAccount(secondStudentForm()).success);

    User* sara = s.users.findUserById("U1");
    User* mona = s.users.findUserById("U2");
    ASSERT_NE(mona, nullptr);
    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31"),
              RegisterResult::OK);

    RegisterResult result =
        s.vehicles.registerVehicle(*mona, "L9", "ABC123", "Honda", "Black", "2099-12-31");

    EXPECT_EQ(result, RegisterResult::DUPLICATE_PLATE);
    EXPECT_TRUE(containsText(feedback::vehicleRegistration(result, 2, {}),
                             "already registered"));
    EXPECT_TRUE(s.vehicles.getVehiclesByOwner("U2").empty());
    EXPECT_EQ(s.vehicles.getVehiclesByOwner("U1").size(), 1u);
}

// ============================================================== TC-09
// Verify that a user can submit a parking permit application using an
// approved registered vehicle and receives a Pending status.

TEST(TC09_SubmitPermitApplication, ApprovedVehicleApplicationIsAcceptedWithPendingStatus) {
    TestSystem s;
    User* sara = studentWithApprovedVehicle(s);
    Vehicle* car = s.vehicles.findByPlate("ABC123");
    ASSERT_NE(car, nullptr);

    string permitId;
    PermitApplyResult result =
        s.permits.applyForRegularPermit(*sara, car, "2026/2027", permitId);

    ASSERT_EQ(result, PermitApplyResult::OK);
    EXPECT_FALSE(permitId.empty());

    // The application is linked to the selected vehicle and is Pending.
    ParkingPermit* permit = s.permits.findPermitById(permitId);
    ASSERT_NE(permit, nullptr);
    EXPECT_EQ(permit->getPlateNumber(), "ABC123");
    EXPECT_EQ(permit->getOwnerId(), "U1");
    EXPECT_EQ(permit->getStatus(), PermitStatus::PENDING);
    EXPECT_TRUE(permit->getQRCode().empty());          // no QR until approved

    // A submission confirmation is shown.
    string confirmation = feedback::permitApplication(result, permitId);
    EXPECT_TRUE(containsText(confirmation, "Permit application submitted"));
    EXPECT_TRUE(containsText(confirmation, permitId));
}

TEST(TC09_SubmitPermitApplication, SubmissionWithoutSelectingAVehicleIsRejected) {
    TestSystem s;
    User* sara = studentWithApprovedVehicle(s);

    string permitId;
    PermitApplyResult result =
        s.permits.applyForRegularPermit(*sara, nullptr, "2026/2027", permitId);

    EXPECT_EQ(result, PermitApplyResult::NO_VEHICLE_SELECTED);
    EXPECT_TRUE(containsText(feedback::permitApplication(result, permitId),
                             "select a vehicle"));

    // No permit application is created.
    EXPECT_TRUE(permitId.empty());
    EXPECT_TRUE(s.permits.getAllPermits().empty());
    EXPECT_TRUE(s.permits.getPermitsByOwner("U1").empty());
}

TEST(TC09_SubmitPermitApplication, VehicleThatIsNotApprovedYetCannotBeUsed) {
    TestSystem s;
    s.users.registerAccount(studentForm());
    User* sara = s.users.findUserById("U1");
    s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31");   // still PENDING

    string permitId;
    PermitApplyResult result = s.permits.applyForRegularPermit(
        *sara, s.vehicles.findByPlate("ABC123"), "2026/2027", permitId);

    EXPECT_EQ(result, PermitApplyResult::VEHICLE_NOT_APPROVED);
    EXPECT_TRUE(s.permits.getAllPermits().empty());
}

// ============================================================== TC-17
// Verify that the system displays real-time availability of the user's
// designated zone and notifies the user when no space is available.

namespace {

void addStaffZone(TestSystem& s) {
    s.parking.addZone(ParkingZone("Z-STAFF", "Staff Zone", UserCategory::STAFF));
    s.parking.addParkingSpace("Z-STAFF", ParkingSpace("SF-01"));
    s.parking.addParkingSpace("Z-STAFF", ParkingSpace("SF-02"));
    s.parking.addParkingSpace("Z-STAFF", ParkingSpace("SF-03"));
}

} // namespace

TEST(TC17_LiveParkingAvailability, ShowsAvailableAndOccupiedCountsOfTheDesignatedZone) {
    TestSystem s;                       // student zone: ST-01, ST-02
    addStaffZone(s);                    // staff zone:   SF-01..SF-03
    s.users.registerAccount(studentForm());
    User* sara = s.users.findUserById("U1");

    ZoneAvailability info = s.parking.getAvailabilityFor(sara->getCategory());

    ASSERT_TRUE(info.zoneFound);
    EXPECT_EQ(info.zoneId, "Z-STUDENT");          // the student's zone, not the staff one
    EXPECT_EQ(info.total, 2);
    EXPECT_EQ(info.available, 2);
    EXPECT_EQ(info.occupied, 0);
    EXPECT_FALSE(info.full);
    EXPECT_TRUE(info.notification.empty());
}

TEST(TC17_LiveParkingAvailability, ReflectsTheLatestDataReceivedFromSensors) {
    TestSystem s;
    s.users.registerAccount(studentForm());
    UserCategory student = s.users.findUserById("U1")->getCategory();
    ParkingSensor sensor("SN-01");

    // A car arrives: the sensor reports ST-01 as occupied.
    ASSERT_TRUE(s.parking.receiveSensorData("Z-STUDENT", "ST-01", sensor, true));
    ZoneAvailability afterArrival = s.parking.getAvailabilityFor(student);
    EXPECT_EQ(afterArrival.available, 1);
    EXPECT_EQ(afterArrival.occupied, 1);
    EXPECT_EQ(s.parking.findZone("Z-STUDENT")->findSpace("ST-01")->getStatus(),
              SpaceStatus::OCCUPIED);

    // The car leaves: the next reading frees the space again.
    ASSERT_TRUE(s.parking.receiveSensorData("Z-STUDENT", "ST-01", sensor, false));
    ZoneAvailability afterDeparture = s.parking.getAvailabilityFor(student);
    EXPECT_EQ(afterDeparture.available, 2);
    EXPECT_EQ(afterDeparture.occupied, 0);

    // Readings for spaces or zones that do not exist are ignored.
    EXPECT_FALSE(s.parking.receiveSensorData("Z-STUDENT", "NOPE", sensor, true));
    EXPECT_FALSE(s.parking.receiveSensorData("Z-NOPE", "ST-01", sensor, true));
}

TEST(TC17_LiveParkingAvailability, NotifiesTheUserWhenAllSpacesAreOccupied) {
    TestSystem s;
    addStaffZone(s);                    // the staff zone stays completely free
    s.users.registerAccount(studentForm());
    UserCategory student = s.users.findUserById("U1")->getCategory();
    ParkingSensor sensor("SN-01");

    s.parking.receiveSensorData("Z-STUDENT", "ST-01", sensor, true);
    EXPECT_TRUE(s.parking.getAvailabilityFor(student).notification.empty());   // 1 space left

    s.parking.receiveSensorData("Z-STUDENT", "ST-02", sensor, true);
    ZoneAvailability full = s.parking.getAvailabilityFor(student);

    EXPECT_TRUE(full.full);
    EXPECT_EQ(full.available, 0);
    EXPECT_EQ(full.occupied, 2);
    EXPECT_TRUE(containsText(full.notification, "No parking spaces are available"));
    EXPECT_TRUE(containsText(full.notification, "designated parking zone"));

    // Free spaces elsewhere do not hide the notification for this zone.
    EXPECT_GT(s.parking.getTotalAvailableSpaces(), 0);
}

// ============================================================== TC-25
// Verify that security personnel can scan a user's QR code at the gate and
// that an unknown QR code is reported and never treated as authorization.

namespace {

struct GateScenario {
    TestSystem& s;
    SecurityPersonnel* guard;
    string qr;

    explicit GateScenario(TestSystem& system) : s(system), guard(nullptr) {
        User* sara = studentWithApprovedVehicle(s);

        string permitId;
        s.permits.applyForRegularPermit(*sara, s.vehicles.findByPlate("ABC123"),
                                        "2026/2027", permitId);
        s.permits.assignZone(permitId, "Z-STUDENT");
        s.permits.approvePermit(permitId);
        qr = s.permits.findPermitById(permitId)->getQRCode();

        s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan", "hany@campus.edu",
                              "Secret@3", "01200000001", "");
        guard = s.staff.loginSecurityPersonnel("hany@campus.edu", "Secret@3");
    }
};

} // namespace

TEST(TC25_ScanUserQrCode, ValidQrCodeIsScannedAndTheSystemReceivesItsData) {
    TestSystem s;
    GateScenario gate(s);
    ASSERT_NE(gate.guard, nullptr);                    // security is logged in
    ASSERT_FALSE(gate.qr.empty());

    // The system receives the QR code data and finds the permit behind it.
    ParkingPermit* permit = s.access.retrieveUserAndPermit(gate.qr);
    ASSERT_NE(permit, nullptr);
    EXPECT_EQ(permit->getOwnerId(), "U1");
    EXPECT_EQ(permit->getPlateNumber(), "ABC123");

    // The scan ends in a positive verification result.
    EXPECT_EQ(gate.guard->scanQRCode(gate.qr, s.access, time(nullptr)), "Access Granted");
}

TEST(TC25_ScanUserQrCode, UnknownQrCodeIsReportedAsNotRecognized) {
    TestSystem s;
    GateScenario gate(s);
    ASSERT_NE(gate.guard, nullptr);

    EXPECT_EQ(gate.guard->scanQRCode("QR-DOES-NOT-EXIST", s.access, time(nullptr)),
              "QR code not recognized");
    EXPECT_EQ(gate.guard->scanQRCode("", s.access, time(nullptr)),
              "QR code not recognized");

    // A real code with one character changed is just as unknown.
    string tampered = gate.qr + "X";
    EXPECT_EQ(gate.guard->scanQRCode(tampered, s.access, time(nullptr)),
              "QR code not recognized");
}

TEST(TC25_ScanUserQrCode, UnknownQrCodeIsNeverTreatedAsValidParkingAuthorization) {
    TestSystem s;
    GateScenario gate(s);
    ASSERT_NE(gate.guard, nullptr);

    ParkingPermit* nothing = s.access.retrieveUserAndPermit("QR-DOES-NOT-EXIST");
    EXPECT_EQ(nothing, nullptr);                                   // no permit behind it
    EXPECT_FALSE(s.access.verifyPermit(nothing, time(nullptr)));   // not valid
    EXPECT_EQ(s.access.displayVerificationResult(
                  s.access.verifyPermit(nothing, time(nullptr))),
              "Access Denied");
    EXPECT_FALSE(gate.guard->makeAccessDecision(
        s.access.verifyPermit(nothing, time(nullptr))));           // gate stays closed

    // And scanning it did not change anything about the real permit.
    EXPECT_EQ(s.permits.getAllPermits().size(), 1u);
    EXPECT_EQ(gate.guard->scanQRCode(gate.qr, s.access, time(nullptr)), "Access Granted");
}
