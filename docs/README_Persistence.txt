# Data persistence (JSON)

All data is saved in ONE local JSON file: smartparking_data.json
(created in the folder the program runs from, so look next to the .exe or the
project folder; delete the file to start again with an empty system).

## What is saved
users (all 3 types + profile data + active/suspended), staff accounts
(Parking Admin, System Admin, Security, with the admins' own 2FA code), vehicles, permits
(regular and visitor, with QR, zone and dates), violations, fines, complaints,
the state of every parking space, and the ID counters (so new IDs never repeat).

## What is NOT saved (on purpose)
- Parking zones: created in main.cpp; only the state of their spaces is saved.
- Fine amounts: fixed in ParkingPolicy.

## When it saves / loads
- Load: once at start-up (main.cpp). First run: no file -> empty system.
- Save: automatically after every menu action and on exit (ui::autosave()).
  The save writes a temporary file first and then replaces the old one.
- If the file is damaged it is renamed to smartparking_data.json.corrupt and the
  program starts empty (nothing is lost, nothing crashes).

## Code map (MVC / SOLID)
- IDataStorage.h     interface (save / load). Views and managers never see JSON.
- JsonStorage.h/.cpp JSON implementation. Replace it with CSV/SQLite without
                     touching the rest (Open/Closed + Dependency Inversion).
- third_party/json/json.hpp   nlohmann/json single header (no installation needed).
- StaffManager      owns all staff accounts; they are created by self-registration.
- Models/Managers    got small getters + restore methods only
                     (e.g. Permit::restoreState, VehicleManager::restoreVehicle).
- ViewHelpers.h      ui::autosave() hook, set once in main.cpp.

## Automated check
tests/PersistenceTests.cpp (GoogleTest) saves a full system, loads it into brand-new
objects and compares everything (IDs, suspended accounts, staff, damaged file).
See README_Tests.txt.

## Known limitation
Passwords are stored as plain text (as in memory); hashing is not implemented.
