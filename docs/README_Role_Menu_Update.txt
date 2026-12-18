Smart Campus Parking - Role/Menu Update

Changes in this version:
1. Removed the System Administrator role from the main menu, registration/login flow, staff model, and administrator view.
2. Main menu now contains User, Parking Administrator, and Security Personnel.
3. Security Personnel menu now contains only Record Violation, View Parking Status, and Logout.
4. Existing legacy SYSTEM_ADMIN entries in smartparking_data.json are ignored on load; they are not converted into Security Personnel accounts.
5. User-side QR permit display and QR generation are preserved. UserView still displays the QR code for approved permits.
6. Permit approval and QR signing/storage logic were not removed.

Build verification:
Compiled all application .cpp files with:
g++ -std=c++17 -Wall -Wextra -pedantic -pthread -Isrc -Ithird_party/json src/*.cpp

The compile completed successfully. Interactive Windows/Code::Blocks runtime testing was not performed in this environment.
