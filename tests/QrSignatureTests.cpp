// Signed permit QR codes: readable text + HMAC signature, no server.
#include <ctime>
#include <gtest/gtest.h>
#include "QrSigner.h"
#include "TestSystem.h"

namespace {

// Registers a student, approves a vehicle and an approved permit with a zone.
ParkingPermit* approvedPermit(TestSystem& s, string& permitId) {
    s.users.addUser(unique_ptr<User>(new Student("U1", "Sara", "sara@cu.edu", "pw1", "20256057")));
    User* sara = s.users.findUserById("U1");
    s.vehicles.registerVehicle(*sara, "L1", "ABC123", "Toyota", "White", "2099-12-31");
    s.vehicles.findByPlate("ABC123")->approve();
    s.permits.applyForRegularPermit(*sara, s.vehicles.findByPlate("ABC123"), "2026/2027", permitId);
    s.permits.approvePermit(permitId);
    s.permits.assignZone(permitId, "Z-STUDENT");   // done after approval, like the admin menu
    return s.permits.findPermitById(permitId);
}

} // namespace

TEST(QrSignature, CardShowsOwnerVehiclePlateZoneAndDates) {
    TestSystem s;
    string id;
    ParkingPermit* p = approvedPermit(s, id);
    string qr = p->getQRCode();

    EXPECT_EQ(qr.rfind("SMART CAMPUS PARKING PERMIT\n", 0), 0u);
    EXPECT_EQ(qrsign::field(qr, "Permit ID"), id);
    EXPECT_EQ(qrsign::field(qr, "Type"), "REGULAR");
    EXPECT_EQ(qrsign::field(qr, "Owner"), "Sara");
    EXPECT_EQ(qrsign::field(qr, "Plate"), "ABC123");
    EXPECT_EQ(qrsign::field(qr, "Vehicle"), "Toyota (White)");
    EXPECT_EQ(qrsign::field(qr, "Zone"), "Z-STUDENT");   // zone assigned after approval is included
    EXPECT_EQ(qrsign::field(qr, "Issued"), qrsign::formatDate(p->getIssueDate()));
    EXPECT_EQ(qrsign::field(qr, "Valid until"), qrsign::formatDateTime(p->getExpiryDate()));
    EXPECT_EQ(qr.substr(qr.rfind("SIG=")).size(), 4u + 32u);
    EXPECT_TRUE(qrsign::verifyPayload(qr));

    // No sensitive data on the card.
    EXPECT_EQ(qr.find("20256057"), string::npos);   // student ID
    EXPECT_EQ(qr.find("sara@cu.edu"), string::npos);
    EXPECT_EQ(qr.find("pw1"), string::npos);
}

TEST(QrSignature, ArabicNamesAndVehiclesWork) {
    TestSystem s;
    string id;
    ParkingPermit* p = approvedPermit(s, id);
    p->setHolderDetails("\xD8\xB3\xD8\xA7\xD8\xB1\xD8\xA9 \xD8\xA3\xD8\xAD\xD9\x85\xD8\xAF",    // سارة أحمد
                        "\xD9\x83\xD9\x8A\xD8\xA7 (\xD8\xA3\xD8\xA8\xD9\x8A\xD8\xB6)");           // كيا (أبيض)
    p->assignZone("Z-OTHER");                                  // re-issues the card
    string qr = p->getQRCode();
    EXPECT_TRUE(qrsign::verifyPayload(qr));
    EXPECT_EQ(qrsign::field(qr, "Owner"), "\xD8\xB3\xD8\xA7\xD8\xB1\xD8\xA9 \xD8\xA3\xD8\xAD\xD9\x85\xD8\xAF");
    EXPECT_NE(s.access.retrieveUserAndPermit(qr), nullptr);
}

TEST(QrSignature, AnyEditOfTheTextBreaksTheSignature) {
    TestSystem s;
    string id;
    string qr = approvedPermit(s, id)->getQRCode();

    string otherPlate = qr;
    otherPlate.replace(otherPlate.find("ABC123"), 6, "ABC124");
    string otherZone = qr;
    otherZone.replace(otherZone.find("Z-STUDENT"), 9, "Z-STAFF-1");
    string otherOwner = qr;
    otherOwner.replace(otherOwner.find("Sara"), 4, "Omar");
    string extended = qr + "0";
    string cut = qr.substr(0, qr.size() - 1);

    EXPECT_FALSE(qrsign::verifyPayload(otherPlate));
    EXPECT_FALSE(qrsign::verifyPayload(otherZone));
    EXPECT_FALSE(qrsign::verifyPayload(otherOwner));
    EXPECT_FALSE(qrsign::verifyPayload(extended));
    EXPECT_FALSE(qrsign::verifyPayload(cut));
    EXPECT_FALSE(qrsign::verifyPayload("SMART CAMPUS PARKING PERMIT\nPermit ID: P1\nSIG=00000000000000000000000000000000"));
    EXPECT_FALSE(qrsign::verifyPayload("http://10.0.0.5:8765/permit/abc"));

    EXPECT_EQ(s.access.retrieveUserAndPermit(otherPlate), nullptr);
    EXPECT_NE(s.access.retrieveUserAndPermit(qr), nullptr);

    // Scanners / pasting add \r, spaces and blank lines: still accepted.
    string messy = "  ";
    for (char c : qr) { if (c == '\n') messy += "  \r\n\r\n  "; else messy += c; }
    EXPECT_NE(s.access.retrieveUserAndPermit(messy + "\r\n"), nullptr);
}

TEST(QrSignature, ACodeSignedWithAnotherKeyIsRejected) {
    TestSystem s;
    string id;
    string qr = approvedPermit(s, id)->getQRCode();
    string realKey = qrsign::keyHex();

    qrsign::setKeyHex(string(64, 'a'));          // an attacker does not know the real key
    qrsign::PermitCard card;
    card.id = id; card.type = "REGULAR"; card.owner = "Sara"; card.plate = "ABC123";
    card.vehicle = "Toyota (White)"; card.zone = "Z-STUDENT";
    card.issued = time(nullptr); card.expiry = time(nullptr) + 100000;
    string forged = qrsign::buildPayload(card);
    qrsign::setKeyHex(realKey);

    EXPECT_FALSE(qrsign::verifyPayload(forged));
    EXPECT_EQ(s.access.retrieveUserAndPermit(forged), nullptr);
    EXPECT_TRUE(qrsign::verifyPayload(qr));
}

TEST(QrSignature, RejectedOrReissuedPermitNoLongerAcceptsTheOldCode) {
    TestSystem s;
    string id;
    ParkingPermit* p = approvedPermit(s, id);
    string oldQr = p->getQRCode();
    ASSERT_NE(s.access.retrieveUserAndPermit(oldQr), nullptr);

    p->assignZone("Z-OTHER");                     // zone change = new signed code
    string newQr = p->getQRCode();
    EXPECT_NE(newQr, oldQr);
    EXPECT_TRUE(qrsign::verifyPayload(oldQr));    // still genuine text...
    EXPECT_EQ(s.access.retrieveUserAndPermit(oldQr), nullptr);   // ...but not the current code
    EXPECT_NE(s.access.retrieveUserAndPermit(newQr), nullptr);
    EXPECT_NE(s.access.explainUnrecognized(oldQr).find("not the permit's current QR"), string::npos);

    p->reject("test");
    EXPECT_EQ(s.access.retrieveUserAndPermit(newQr), nullptr);
}

TEST(QrSignature, SameDataGivesTheSameCodeAndTheKeyIsSavedWithTheData) {
    const string file = "qr_sig_data.json";
    std::remove(file.c_str());
    string id, qr, key;
    {
        TestSystem s(file);
        qr = approvedPermit(s, id)->getQRCode();
        key = qrsign::keyHex();
        ASSERT_TRUE(s.storage.save());
    }
    qrsign::setKeyHex(string(64, 'b'));          // simulate a new program run with no key yet
    {
        TestSystem s(file);
        ASSERT_TRUE(s.storage.load());
        ParkingPermit* p = s.permits.findPermitById(id);
        ASSERT_NE(p, nullptr);
        EXPECT_EQ(p->getQRCode(), qr);            // loading never changes the QR text
        EXPECT_EQ(qrsign::keyHex(), key);         // the key came back from the file
        EXPECT_NE(s.access.retrieveUserAndPermit(qr), nullptr);
    }
    std::remove(file.c_str());
}

TEST(QrSignature, OldStyleLinkQrIsUpgradedToASignedOne) {
    TestSystem s;
    string id;
    ParkingPermit* p = approvedPermit(s, id);
    p->restoreState(PermitStatus::APPROVED, p->getApplicationDate(), p->getIssueDate(),
                    p->getExpiryDate(), "http://192.168.1.5:8765/permit/abcdef", "",
                    p->getOwnerId(), p->getPlateNumber(), p->getZoneId(), true);
    EXPECT_EQ(s.permits.upgradeLegacyQRCodes(), 1);
    EXPECT_TRUE(qrsign::verifyPayload(p->getQRCode()));
    EXPECT_EQ(s.permits.upgradeLegacyQRCodes(), 0);

    // the previous one-line "SCP1|..." format is upgraded as well
    p->restoreState(PermitStatus::APPROVED, p->getApplicationDate(), p->getIssueDate(),
                    p->getExpiryDate(), "SCP1|ID=P1|PLATE=ABC123|TYPE=REGULAR|ZONE=Z|EXP=2027-01-01T00:00Z|SIG=843f40e9692d135ae70d83fe84809075",
                    "", p->getOwnerId(), p->getPlateNumber(), p->getZoneId(), true);
    EXPECT_EQ(s.permits.upgradeLegacyQRCodes(), 1);
    EXPECT_EQ(qrsign::field(p->getQRCode(), "Owner"), "Sara");
}

TEST(QrSignature, GuardGetsAGoodReasonWhenACodeIsNotRecognised) {
    TestSystem s;
    string id;
    string qr = approvedPermit(s, id)->getQRCode();
    EXPECT_NE(s.access.explainUnrecognized("hello").find("not a Smart Campus"), string::npos);
    EXPECT_NE(s.access.explainUnrecognized(qr + "x").find("NOT valid"), string::npos);
}
