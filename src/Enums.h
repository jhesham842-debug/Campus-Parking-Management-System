
#ifndef ENUMS_H
#define ENUMS_H

enum class UserCategory {
    STUDENT,
    STAFF,
    VISITOR
};

enum class RegistrationStatus {
    PENDING,
    APPROVED,
    REJECTED
};

enum class PermitStatus {
    PENDING,
    APPROVED,
    REJECTED,
    EXPIRED
};

enum class SpaceStatus {
    AVAILABLE,
    OCCUPIED,
    OUT_OF_SERVICE
};

enum class SensorStatus {
    ACTIVE,
    OFFLINE,
    FAULTY
};

enum class ViolationType {
    WRONG_ZONE,
    NO_PERMIT,
    EXPIRED_PERMIT,
    OVERSTAY
};

enum class ViolationStatus {
    RECORDED,
    CONFIRMED,
    REJECTED
};


enum class PaymentStatus {
    UNPAID,
    PAID
};

enum class ComplaintStatus {
    SUBMITTED,
    IN_REVIEW,
    RESOLVED
};
enum class PermitApplyResult {
    OK,
    VEHICLE_NOT_APPROVED,
    ACTIVE_PERMIT_EXISTS,
    CATEGORY_NOT_ALLOWED,
    NO_VEHICLE_SELECTED,
    INVALID_DATA
};

enum class RegisterResult {
    OK,
    LIMIT_REACHED,
    DUPLICATE_PLATE,
    DUPLICATE_LICENSE,  // the vehicle license number is already registered
    INVALID_DATA,
    INVALID_PLATE,      // plate does not follow the supported format
    INVALID_EXPIRY      // license expiry is not a valid future date
};

#endif
