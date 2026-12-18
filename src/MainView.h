#ifndef MAINVIEW_H
#define MAINVIEW_H

#include <string>
#include "UserView.h"
#include "AdministratorView.h"
#include "SecurityView.h"
#include "StaffManager.h"

class MainView {
private:
    UserView& userView;
    AdministratorView& administratorView;
    SecurityView& securityView;
    StaffManager& staffManager;

    void parkingAdministratorMenu();
    void securityMenu();

    // Staff create their own accounts here (nothing is hard-coded in main).
    void registerStaff(StaffRole role, const std::string& title);

    static bool verifyTwoFactor(Administrator& admin);

public:
    MainView(UserView& u, AdministratorView& a, SecurityView& s,
             StaffManager& staff);
    void run();
};

#endif
