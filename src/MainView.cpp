#include "MainView.h"
#include "ViewHelpers.h"
#include "Validation.h"
#include <iostream>

using namespace std;

static const int MAX_ATTEMPTS = 3;

MainView::MainView(UserView& u, AdministratorView& a, SecurityView& s,
                   StaffManager& staff)
    : userView(u), administratorView(a), securityView(s),
      staffManager(staff) {}

bool MainView::verifyTwoFactor(Administrator& admin) {
    for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt) {
        string code = ui::readValidated("2FA code (6 digits): ", [](const string& v) {
            return v.size() == 6 && validation::allDigits(v) ? string() : "2FA code must contain exactly 6 digits.";
        });
        if (admin.verify2FA(code)) return true;
        cout << "The code is not correct for this account (" << attempt << "/" << MAX_ATTEMPTS << ").\n";
    }
    cout << "Too many failed attempts. Returning to the main menu.\n";
    return false;
}

void MainView::registerStaff(StaffRole role, const string& title) {
    cout << "\n--- " << title << " Registration ---\n";

    // Every field is checked as soon as Enter is pressed (format AND duplicates
    // against staff and users). Only the wrong field is asked again, so the
    // person continues from where they stopped.
    auto ask = [this](const string& prompt, StaffField field) {
        return ui::readValidated(prompt, [this, field](const string& v) {
            return staffManager.fieldProblem(field, v);
        });
    };

    string id = ask("Staff ID: ", StaffField::ID);
    string name = ask("Full name (3 to 5 names): ", StaffField::NAME);
    string email = ask("Email: ", StaffField::EMAIL);
    string password = ask("Password (min " + to_string(StaffManager::MIN_PASSWORD_LENGTH)
                          + " characters, upper, lower, digit, symbol): ", StaffField::PASSWORD);
    string phone = ask("Phone (11 digits, e.g. 01012345678): ", StaffField::PHONE);

    string twoFactor;
    if (role != StaffRole::SECURITY) {
        twoFactor = ask("Choose your 2FA code (6 digits): ", StaffField::TWO_FACTOR);
    }

    switch (staffManager.registerStaff(role, id, name, email, password,
                                       phone, twoFactor)) {
        case StaffRegisterResult::OK:
            cout << "Account created. You can log in now.\n";
            ui::autosave();
            break;
        case StaffRegisterResult::INVALID_DATA:
            cout << "Registration failed: invalid data (check the e-mail and empty fields).\n";
            break;
        case StaffRegisterResult::INVALID_NAME:
            cout << "Registration failed: " << validation::nameRule() << "\n";
            break;
        case StaffRegisterResult::INVALID_PHONE:
            cout << "Registration failed: " << validation::phoneRule() << "\n";
            break;
        case StaffRegisterResult::WEAK_PASSWORD:
            cout << "Registration failed: " << validation::passwordRule() << "\n";
            break;
        case StaffRegisterResult::DUPLICATE_PHONE:
            cout << "Registration failed: " << validation::phoneTakenRule() << "\n";
            break;
        case StaffRegisterResult::DUPLICATE_NAME:
            cout << "Registration failed: " << validation::nameTakenRule() << "\n";
            break;
        case StaffRegisterResult::DUPLICATE_PASSWORD:
            cout << "Registration failed: " << validation::passwordTakenRule() << "\n";
            break;
        case StaffRegisterResult::INVALID_2FA:
            cout << "Registration failed: the 2FA code must be exactly 6 digits.\n";
            break;
        case StaffRegisterResult::DUPLICATE_ID:
            cout << "Registration failed: this staff ID already exists.\n";
            break;
        case StaffRegisterResult::DUPLICATE_EMAIL:
            cout << "Registration failed: this e-mail is already used.\n";
            break;
    }
}

void MainView::parkingAdministratorMenu() {
    const string title = "Parking Administrator";
    while (true) {
        cout << "\n--- " << title << " ---\n1. Login\n2. Register\n0. Back\n";
        string op = ui::readMenuChoice("Choose: ", "120");

        if (op == "1") {
            for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt) {
                string email = ui::readLine("Email: ");
                string password = ui::readLine("Password: ");
                ParkingAdministrator* admin =
                    staffManager.loginParkingAdministrator(email, password);
                if (admin) {
                    if (verifyTwoFactor(*admin)) administratorView.run(*admin);
                    return;
                }
                cout << "Invalid credentials (" << attempt << "/" << MAX_ATTEMPTS << ").\n";
            }
            cout << "Too many failed attempts. Returning to the main menu.\n";
            return;
        }
        else if (op == "2") registerStaff(StaffRole::PARKING_ADMIN, title);
        else if (op == "0") return;
        else cout << "Invalid option.\n";
    }
}

void MainView::securityMenu() {
    const string title = "Security Personnel";
    while (true) {
        cout << "\n--- " << title << " ---\n1. Login\n2. Register\n0. Back\n";
        string op = ui::readMenuChoice("Choose: ", "120");

        if (op == "1") {
            for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt) {
                string email = ui::readLine("Email: ");
                string password = ui::readLine("Password: ");
                SecurityPersonnel* officer =
                    staffManager.loginSecurityPersonnel(email, password);
                if (officer) {
                    securityView.run(*officer);
                    return;
                }
                cout << "Invalid credentials (" << attempt << "/" << MAX_ATTEMPTS << ").\n";
            }
            cout << "Too many failed attempts. Returning to the main menu.\n";
            return;
        }
        else if (op == "2") registerStaff(StaffRole::SECURITY, title);
        else if (op == "0") return;
        else cout << "Invalid option.\n";
    }
}

void MainView::run() {
    while (true) {
        ui::autosave();
        cout << "\n===== SMART CAMPUS PARKING SYSTEM =====\n"
             << "1. User\n"
             << "2. Parking Administrator\n"
             << "3. Security Personnel\n"
             << "0. Exit\n";
        string op = ui::readMenuChoice("Choose an option: ", "1230");

        if (op == "1") userView.run();
        else if (op == "2") parkingAdministratorMenu();
        else if (op == "3") securityMenu();
        else if (op == "0") {
            ui::autosave();
            cout << "Thank you for using Smart Campus Parking.\n";
            return;
        } else {
            cout << "Invalid option.\n";
        }
    }
}
