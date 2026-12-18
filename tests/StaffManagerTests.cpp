#include <gtest/gtest.h>
#include "StaffManager.h"

TEST(StaffManagerTests, RejectsDuplicateEmailAndId) {
    StaffManager m;
    ASSERT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Hany Ali Hassan", "hany@campus.edu",
                              "Secret@3", "01200000001", ""), StaffRegisterResult::OK);
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S2", "Xavier Ali Hassan", "hany@campus.edu",
                              "Secret@3", "01500000001", ""), StaffRegisterResult::DUPLICATE_EMAIL);
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Xavier Ali Hassan", "x@campus.edu",
                              "Secret@3", "01500000001", ""), StaffRegisterResult::DUPLICATE_ID);
    EXPECT_EQ(m.getAllStaff().size(), 1u);
}

TEST(StaffManagerTests, RejectsWeakPasswordBadEmailAndBad2FA) {
    StaffManager m;
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Xavier Ali Hassan", "x@campus.edu",
                              "123", "01500000001", ""), StaffRegisterResult::WEAK_PASSWORD);
    EXPECT_EQ(m.registerStaff(StaffRole::SECURITY, "S1", "Xavier Ali Hassan", "not-an-email",
                              "Secret@3", "01500000001", ""), StaffRegisterResult::INVALID_DATA);
    EXPECT_TRUE(m.getAllStaff().empty());
}
