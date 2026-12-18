// Data validation tests (GoogleTest): names, phone, national ID, e-mail,
// password, plate, license expiry, and the "administrator phone" rule.
#include <string>
#include <gtest/gtest.h>
#include "TestSystem.h"
#include "Validation.h"
#include "Messages.h"
#include "UserController.h"
#include <cstdio>

using std::string;

namespace {

RegistrationData validForm() {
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

bool hasMessage(const RegistrationResult& r, const string& text) {
    for (const string& m : r.messages) {
        if (m == text) return true;
    }
    return false;
}

} // namespace

TEST(Validation, FullNameNeedsThreeToFiveParts) {
    EXPECT_TRUE(validation::isValidFullName("Sara Ahmed Ali"));
    EXPECT_TRUE(validation::isValidFullName("Sara Ahmed Ali Hassan Omar"));
    EXPECT_TRUE(validation::isValidFullName("محمد أحمد علي"));
    EXPECT_FALSE(validation::isValidFullName("Sara Ahmed"));
    EXPECT_FALSE(validation::isValidFullName("Sara Ahmed Ali Hassan Omar Zaki"));
    EXPECT_FALSE(validation::isValidFullName("Sara Ahmed Al1"));
    EXPECT_FALSE(validation::isValidFullName("Dr. Sara Ahmed"));
    EXPECT_FALSE(validation::isValidFullName(""));
}

TEST(Validation, EgyptianPhoneAndNationalId) {
    EXPECT_TRUE(validation::isValidPhone("01012345678"));
    EXPECT_TRUE(validation::isValidPhone("01112345678"));
    EXPECT_TRUE(validation::isValidPhone("01212345678"));
    EXPECT_TRUE(validation::isValidPhone("01512345678"));
    EXPECT_FALSE(validation::isValidPhone("01312345678"));      // wrong prefix
    EXPECT_FALSE(validation::isValidPhone("0101234567"));       // 10 digits
    EXPECT_FALSE(validation::isValidPhone("010123456789"));     // 12 digits
    EXPECT_FALSE(validation::isValidPhone("+201012345678"));
    EXPECT_TRUE(validation::isValidNationalId("29901011234567"));
    EXPECT_FALSE(validation::isValidNationalId("2990101123456"));
    EXPECT_FALSE(validation::isValidNationalId("2990101123456a"));
}

TEST(Validation, EmailAndPasswordRules) {
    EXPECT_TRUE(validation::isValidEmail("sara.ahmed@cu.edu.eg"));
    EXPECT_FALSE(validation::isValidEmail("sara@cu"));
    EXPECT_FALSE(validation::isValidEmail("sara@@cu.edu"));
    EXPECT_FALSE(validation::isValidEmail("sa..ra@cu.edu"));
    EXPECT_FALSE(validation::isValidEmail("a@.com"));
    EXPECT_FALSE(validation::isValidEmail("a@b."));

    EXPECT_TRUE(validation::isStrongPassword("Pw@123"));
    EXPECT_FALSE(validation::isStrongPassword("Pw@12"));        // too short
    EXPECT_FALSE(validation::isStrongPassword("pw@1234"));      // no uppercase
    EXPECT_FALSE(validation::isStrongPassword("PW@1234"));      // no lowercase
    EXPECT_FALSE(validation::isStrongPassword("Pw@abcd"));      // no digit
    EXPECT_FALSE(validation::isStrongPassword("Pw123456"));     // no special character
}

TEST(Validation, RegistrationReportsEveryBrokenRule) {
    TestSystem s;
    RegistrationData form = validForm();
    form.name = "Sara";
    form.nationalId = "123";
    form.phone = "01312345678";
    form.password = "weak";

    RegistrationResult result = s.users.registerAccount(form);

    EXPECT_FALSE(result.success);
    EXPECT_TRUE(hasMessage(result, validation::nameRule()));
    EXPECT_TRUE(hasMessage(result, validation::nationalIdRule()));
    EXPECT_TRUE(hasMessage(result, validation::phoneRule()));
    EXPECT_TRUE(hasMessage(result, validation::passwordRule()));
    EXPECT_TRUE(s.users.getAllUsers().empty());

    EXPECT_TRUE(s.users.registerAccount(validForm()).success);
    EXPECT_EQ(s.users.findUserById("U1")->getNationalId(), "29901011234567");
}

TEST(Validation, EmailIsUniqueAcrossUsersAndStaffIgnoringCase) {
    TestSystem s;
    ASSERT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "Guard@Campus.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::OK);

    RegistrationData form = validForm();
    form.email = "guard@campus.edu";
    RegistrationResult result = s.users.registerAccount(form);
    EXPECT_FALSE(result.success);
    EXPECT_TRUE(hasMessage(result, "This email is already registered."));

    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
}

TEST(Validation, StaffRegistrationChecksNamePhoneAndPassword) {
    StaffManager m;
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali", "h@campus.edu",
              "Secret@3", "01200000001", ""), StaffRegisterResult::INVALID_NAME);
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan", "h@campus.edu",
              "Secret@3", "0120000", ""), StaffRegisterResult::INVALID_PHONE);
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan", "h@campus.edu",
              "secret3", "01200000001", ""), StaffRegisterResult::WEAK_PASSWORD);
    EXPECT_TRUE(m.getAllStaff().empty());
}

TEST(Validation, PhoneIsUniqueAcrossEveryKindOfAccount) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);      // phone 01012345678

    // Neither an administrator nor security personnel can take a user's phone ...
    EXPECT_EQ(s.staff.registerStaff(StaffRole::PARKING_ADMIN, "A1", "Omar Ali Hassan",
              "omar@campus.edu", "Secret@1", "01012345678", "654321"),
              StaffRegisterResult::DUPLICATE_PHONE);
    EXPECT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "hany@campus.edu", "Secret@3", "01012345678", ""), StaffRegisterResult::DUPLICATE_PHONE);

    ASSERT_EQ(s.staff.registerStaff(StaffRole::PARKING_ADMIN, "A1", "Omar Ali Hassan",
              "omar@campus.edu", "Secret@1", "01155555555", "654321"), StaffRegisterResult::OK);
    ASSERT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "hany@campus.edu", "Secret@3", "01266666666", ""), StaffRegisterResult::OK);

    // ... a user cannot take a staff phone, nor another user's phone.
    RegistrationData form = validForm();
    form.userId = "U2";
    form.name = "Mona Said Fathy";
    form.email = "mona@cu.edu";
    form.nationalId = "30001011234567";
    form.universityId = "20256058";
    form.password = "Other@123";
    for (const char* taken : {"01155555555", "01266666666", "01012345678"}) {
        form.phone = taken;
        RegistrationResult result = s.users.registerAccount(form);
        EXPECT_FALSE(result.success) << taken;
        EXPECT_TRUE(hasMessage(result, validation::phoneTakenRule())) << taken;
    }
    form.phone = "01577777777";
    EXPECT_TRUE(s.users.registerAccount(form).success);
}

TEST(Validation, NamePasswordAndIdsCannotRepeatBetweenAnyTwoAccounts) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);   // Sara Ahmed Ali / Pw@1234

    // Staff: same name (any case / spacing) or same password as a USER is refused.
    EXPECT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "  sara   AHMED ali ",
              "g@campus.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::DUPLICATE_NAME);
    EXPECT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "g@campus.edu", "Pw@1234", "01200000001", ""), StaffRegisterResult::DUPLICATE_PASSWORD);
    ASSERT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "g@campus.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::OK);

    // Users: same name / password as STAFF, and same national ID / university ID
    // as another user, are refused - each with its own message.
    RegistrationData form = validForm();
    form.userId = "U2";
    form.email = "other@cu.edu";
    form.phone = "01099999999";
    form.name = "hany ali hassan";
    form.password = "Secret@3";
    RegistrationResult result = s.users.registerAccount(form);
    EXPECT_FALSE(result.success);
    EXPECT_TRUE(hasMessage(result, validation::nameTakenRule()));
    EXPECT_TRUE(hasMessage(result, validation::passwordTakenRule()));
    EXPECT_TRUE(hasMessage(result, validation::nationalIdTakenRule()));      // copied from validForm()
    EXPECT_TRUE(hasMessage(result, validation::universityIdTakenRule()));

    form.name = "Mona Said Fathy";
    form.password = "Other@123";
    form.nationalId = "30001011234567";
    form.universityId = "20256058";
    EXPECT_TRUE(s.users.registerAccount(form).success);
}

TEST(Validation, EachFieldIsCheckedAloneRightAfterItIsTyped) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
    ASSERT_EQ(s.staff.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan",
              "guard@campus.edu", "Secret@3", "01200000001", ""), StaffRegisterResult::OK);

    using F = RegistrationField;
    // A good value gives "", a bad one gives the message for THAT field only.
    EXPECT_EQ(s.users.fieldProblem(F::NAME, "Mona Said Fathy"), "");
    EXPECT_EQ(s.users.fieldProblem(F::NAME, "Mona"), validation::nameRule());
    EXPECT_EQ(s.users.fieldProblem(F::NAME, "Hany Ali Hassan"), validation::nameTakenRule());
    EXPECT_EQ(s.users.fieldProblem(F::PHONE, "0101"), validation::phoneRule());
    EXPECT_EQ(s.users.fieldProblem(F::PHONE, "01200000001"), validation::phoneTakenRule());
    EXPECT_EQ(s.users.fieldProblem(F::EMAIL, "bad"), validation::emailRule());
    EXPECT_EQ(s.users.fieldProblem(F::EMAIL, "GUARD@campus.edu"), validation::emailTakenRule());
    EXPECT_EQ(s.users.fieldProblem(F::PASSWORD, "abc"), validation::passwordRule());
    EXPECT_EQ(s.users.fieldProblem(F::PASSWORD, "Secret@3"), validation::passwordTakenRule());
    EXPECT_EQ(s.users.fieldProblem(F::NATIONAL_ID, "123"), validation::nationalIdRule());
    EXPECT_EQ(s.users.fieldProblem(F::USER_ID, "U1"), "This User ID is already taken.");

    using S = StaffField;
    EXPECT_EQ(s.staff.fieldProblem(S::NAME, "Sara Ahmed Ali"), validation::nameTakenRule());
    EXPECT_EQ(s.staff.fieldProblem(S::PHONE, "01012345678"), validation::phoneTakenRule());
    EXPECT_EQ(s.staff.fieldProblem(S::PASSWORD, "Pw@1234"), validation::passwordTakenRule());
    EXPECT_EQ(s.staff.fieldProblem(S::EMAIL, "sara@cu.edu"), validation::emailTakenRule());
    EXPECT_EQ(s.staff.fieldProblem(S::ID, "S1"), "This staff ID already exists.");
    EXPECT_EQ(s.staff.fieldProblem(S::TWO_FACTOR, "12345"), "2FA code must contain exactly 6 digits.");
    EXPECT_EQ(s.staff.fieldProblem(S::PHONE, "01511111111"), "");
}

TEST(Validation, ProfileUpdateCannotTakeSomeoneElsesPhoneNationalIdOrLicense) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
    RegistrationData other = validForm();
    other.userId = "U2";
    other.name = "Mona Said Fathy";
    other.email = "mona@cu.edu";
    other.phone = "01111111111";
    other.nationalId = "30001011234567";
    other.universityId = "20256058";
    other.password = "Other@123";
    ASSERT_TRUE(s.users.registerAccount(other).success);
    s.users.findUserById("U1")->setDrivingLicense("DL-100");

    UserController controller(s.users);
    EXPECT_EQ(controller.checkProfile("U2", "01012345678", ""), validation::phoneTakenRule());
    EXPECT_EQ(controller.checkProfile("U2", "", "29901011234567"), validation::nationalIdTakenRule());
    EXPECT_EQ(controller.checkProfile("U2", "", "", "dl 100"), validation::drivingLicenseTakenRule());
    EXPECT_EQ(controller.checkProfile("U2", "01111111111", "30001011234567"), "");   // own values
    EXPECT_EQ(controller.checkProfile("U2", "01522222222", "", "DL-200"), "");
}

TEST(Validation, VehicleLicenseNumberCannotBeRegisteredTwice) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
    User* sara = s.users.findUserById("U1");
    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "LIC-1", "ABC123", "Toyota", "White", "2099-12-31"),
              RegisterResult::OK);
    EXPECT_TRUE(s.vehicles.licenseExists("lic 1"));
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "lic-1", "XYZ789", "Kia", "Red", "2099-12-31"),
              RegisterResult::DUPLICATE_LICENSE);
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "LIC-2", "abc 123", "Kia", "Red", "2099-12-31"),
              RegisterResult::DUPLICATE_PLATE);
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "LIC-2", "XYZ789", "Kia", "Red", "2099-12-31"),
              RegisterResult::OK);
}

TEST(Validation, PlateFormatAndLicenseExpiry) {
    EXPECT_TRUE(validation::isValidPlate("ABC123"));
    EXPECT_TRUE(validation::isValidPlate("abc 123"));
    EXPECT_TRUE(validation::isValidPlate("أ ب ج 1234"));
    EXPECT_TRUE(validation::isValidPlate("AB-12"));
    EXPECT_FALSE(validation::isValidPlate("ABCD123"));          // 4 letters
    EXPECT_FALSE(validation::isValidPlate("ABC12345"));         // 5 digits
    EXPECT_FALSE(validation::isValidPlate("123ABC"));
    EXPECT_FALSE(validation::isValidPlate("ABC"));
    EXPECT_FALSE(validation::isValidPlate("AB@123"));

    EXPECT_TRUE(validation::isValidFutureDate("2099-12-31"));
    EXPECT_FALSE(validation::isValidFutureDate("2020-01-01"));  // past
    EXPECT_FALSE(validation::isValidFutureDate("2099-02-30"));  // not a real date
    EXPECT_FALSE(validation::isValidFutureDate("2099-13-01"));
    EXPECT_FALSE(validation::isValidFutureDate("31/12/2099"));
    EXPECT_FALSE(validation::isValidFutureDate(""));
}

TEST(Validation, VehicleRegistrationChecksPlateExpiryAndGlobalUniqueness) {
    TestSystem s;
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
    RegistrationData other = validForm();
    other.userId = "U2";
    other.name = "Mona Said Fathy";
    other.email = "mona@cu.edu";
    other.phone = "01111111111";
    other.nationalId = "30001011234567";
    other.universityId = "20256058";
    other.password = "Other@123";
    ASSERT_TRUE(s.users.registerAccount(other).success);
    User* sara = s.users.findUserById("U1");
    User* mona = s.users.findUserById("U2");

    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABCD1", "Kia", "Red", "2099-12-31"),
              RegisterResult::INVALID_PLATE);
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Kia", "Red", "2020-01-01"),
              RegisterResult::INVALID_EXPIRY);
    EXPECT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Kia", "Red", ""),
              RegisterResult::INVALID_EXPIRY);
    EXPECT_TRUE(s.vehicles.getVehiclesByOwner("U1").empty());

    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Kia", "Red", "2099-12-31"),
              RegisterResult::OK);
    EXPECT_EQ(s.vehicles.findByPlate("ABC123")->getLicenseExpiry(), "2099-12-31");

    // The same plate (even written differently) cannot be registered by anyone else.
    EXPECT_EQ(s.vehicles.registerVehicle(*mona, "L2", "abc 123", "Fiat", "Blue", "2099-12-31"),
              RegisterResult::DUPLICATE_PLATE);
}


TEST(VehicleUpdate, UserCanChangeOnlyTheirVehicleLicenseExpiry) {
    TestSystem s("vehicle_expiry_update_test.json");
    ASSERT_TRUE(s.users.registerAccount(validForm()).success);
    User* sara = s.users.findUserById("U1");
    ASSERT_NE(sara, nullptr);
    ASSERT_EQ(s.vehicles.registerVehicle(*sara, "LIC-1", "ABC123", "Toyota",
                                         "White", "2099-12-31"), RegisterResult::OK);
    Vehicle* vehicle = s.vehicles.findByPlate("ABC123");
    ASSERT_NE(vehicle, nullptr);
    vehicle->approve();

    EXPECT_TRUE(s.vehicles.updateVehicleLicenseExpiry("ABC123", "U1", "2098-06-30"));
    EXPECT_EQ(vehicle->getLicenseExpiry(), "2098-06-30");
    EXPECT_EQ(vehicle->getLicenseNumber(), "LIC-1");
    EXPECT_EQ(vehicle->getPlateNumber(), "ABC123");
    EXPECT_EQ(vehicle->getModel(), "Toyota");
    EXPECT_EQ(vehicle->getColor(), "White");
    EXPECT_EQ(vehicle->getOwnerId(), "U1");
    EXPECT_EQ(vehicle->getStatus(), RegistrationStatus::APPROVED);

    // Invalid dates and attempts by another account are rejected without changes.
    EXPECT_FALSE(s.vehicles.updateVehicleLicenseExpiry("ABC123", "U1", "2020-01-01"));
    EXPECT_FALSE(s.vehicles.updateVehicleLicenseExpiry("ABC123", "U1", "2099-02-30"));
    EXPECT_FALSE(s.vehicles.updateVehicleLicenseExpiry("ABC123", "U2", "2098-06-30"));
    EXPECT_EQ(vehicle->getLicenseExpiry(), "2098-06-30");

    ASSERT_TRUE(s.storage.save());
    TestSystem restored("vehicle_expiry_update_test.json");
    ASSERT_TRUE(restored.storage.load());
    Vehicle* loaded = restored.vehicles.findByPlate("ABC123");
    ASSERT_NE(loaded, nullptr);
    EXPECT_EQ(loaded->getLicenseExpiry(), "2098-06-30");
    EXPECT_EQ(loaded->getLicenseNumber(), "LIC-1");
    EXPECT_EQ(loaded->getModel(), "Toyota");
    EXPECT_EQ(loaded->getColor(), "White");
    EXPECT_EQ(loaded->getOwnerId(), "U1");
    EXPECT_EQ(loaded->getStatus(), RegistrationStatus::APPROVED);
    std::remove("vehicle_expiry_update_test.json");
}

TEST(Validation, PermitConfirmationPrintsEachSentenceOnItsOwnLine) {
    EXPECT_EQ(feedback::permitApplication(PermitApplyResult::OK, "P1"),
              "Permit application submitted.\n"
              "Permit ID: P1.\n"
              "Status: PENDING, waiting for administrator approval.");
}
