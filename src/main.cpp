#ifdef _WIN32
// Include Windows headers before project headers that may import std::byte.
#include <windows.h>
#endif

#include "MainView.h"

#include "UserManager.h"
#include "StaffManager.h"
#include "AccountLinks.h"
#include "VehicleManager.h"
#include "PermitManager.h"
#include "ParkingManager.h"
#include "ViolationManager.h"
#include "ComplaintManager.h"
#include "ParkingPolicy.h"
#include "AccessVerificationSystem.h"
#include "JsonStorage.h"
#include "ViewHelpers.h"
#include <cstdlib>

int main() {
#ifdef _WIN32
    // Arabic names must reach the program as UTF-8 (needed by the name check).
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    // Managers: data/business collections
    UserManager userManager;
    StaffManager staffManager;   // staff accounts are created by the staff themselves
    VehicleManager vehicleManager;
    PermitManager permitManager;
    ParkingManager parkingManager;
    ComplaintManager complaintManager;
    ParkingPolicy parkingPolicy;
    ViolationManager violationManager(parkingPolicy, vehicleManager);
    AccessVerificationSystem accessSystem(permitManager);

    // Controllers: application operations
    UserController userController(userManager);
    VehicleController vehicleController(vehicleManager);
    PermitController permitController(permitManager);
    ParkingController parkingController(parkingManager);
    ComplaintController complaintController(complaintManager);
    ViolationController violationController(violationManager);

    SecurityController securityController(accessSystem);

    // Initial parking data for demonstration
    parkingController.addZone(
        ParkingZone("Z-STUDENT", "Student Zone", UserCategory::STUDENT));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-01"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-02"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-03"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-04"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-05"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-06"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-07"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-08"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-09"));
    parkingController.addParkingSpace("Z-STUDENT", ParkingSpace("ST-10"));

    parkingController.addZone(
        ParkingZone("Z-STAFF", "Staff Zone", UserCategory::STAFF));
    parkingController.addParkingSpace("Z-STAFF", ParkingSpace("SF-01"));
    parkingController.addParkingSpace("Z-STAFF", ParkingSpace("SF-02"));
    parkingController.addParkingSpace("Z-STAFF", ParkingSpace("SF-03"));
    parkingController.addParkingSpace("Z-STAFF", ParkingSpace("SF-04"));
    parkingController.addParkingSpace("Z-STAFF", ParkingSpace("SF-05"));

    parkingController.addZone(
        ParkingZone("Z-VISITOR", "Visitor Zone", UserCategory::VISITOR));
    parkingController.addParkingSpace("Z-VISITOR", ParkingSpace("V-01"));
    parkingController.addParkingSpace("Z-VISITOR", ParkingSpace("V-02"));
    parkingController.addParkingSpace("Z-VISITOR", ParkingSpace("V-03"));
    parkingController.addParkingSpace("Z-VISITOR", ParkingSpace("V-04"));
    parkingController.addParkingSpace("Z-VISITOR", ParkingSpace("V-05"));

    // Data persistence: load the saved data (if any) and save after every action.
    // Zones are created above, so the saved state of the spaces can be applied to them.
    JsonStorage storage("smartparking_data.json", userManager, staffManager,
                        vehicleManager, permitManager, violationManager,
                        complaintManager, parkingManager);

    if (storage.load()) {
        std::cout << "Saved data loaded from smartparking_data.json\n";
    } else {
        std::cout << "No saved data found. Starting with an empty system.\n";
    }

    // Start the automatic, background-only sensor simulation after loading saved state.
    parkingManager.startAutomaticSimulation();
    std::cout << "Automatic parking sensor simulation started (6-second cycle).\n";

    // QR codes are signed text (QrSigner.h): no server is needed. Permits made
    // by an older version are given owner/vehicle text and a signed QR once.
    for (ParkingPermit* permit : permitManager.getAllPermits()) {
        if (!permit->hasHolderDetails()) {
            User* owner = userManager.findUserById(permit->getOwnerId());
            Vehicle* car = vehicleManager.findByPlate(permit->getPlateNumber());
            permit->setHolderDetails(owner ? owner->getName() : "",
                                     car ? vehicleDescription(*car) : "");
        }
    }
    if (permitManager.upgradeLegacyQRCodes() > 0) {
        std::cout << "Old permit QR codes were upgraded to the new signed QR format.\n";
        storage.save();
    }

    // One person = one account: name, phone, e-mail and password can never
    // repeat between users and staff (checked while typing and at registration).
    linkAccountManagers(userManager, staffManager);

    ui::saveHook() = [&storage]() {
        if (!storage.save()) {
            std::cout << "Warning: could not save data to smartparking_data.json\n";
        }
    };

    // Views
    UserView userView(userController, vehicleController, permitController,
                      parkingController, complaintController,
                      violationController);

    AdministratorView administratorView(
        vehicleController, permitController, violationController,
        complaintController, userController, parkingController);

    SecurityView securityView(securityController, violationController,
                              parkingController, userController,
                              vehicleController);

    MainView mainView(userView, administratorView, securityView, staffManager);

    mainView.run();
    parkingManager.stopAutomaticSimulation();
    if (!storage.save())
        std::cout << "Warning: final parking/sensor state could not be saved.\n";
    return 0;
}
