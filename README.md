# Smart Campus Parking Management System

A console application written in **C++17** that manages parking on a university campus:
user accounts, vehicles, parking permits (with signed QR codes), parking zones and spaces,
violations and fines, complaints, and security access checks. All data is saved to a JSON file.

## Features

- **Three kinds of users:** students, university staff and visitors, each with their own registration rules.
- **Staff accounts:** parking administrators (with a 2FA code) and security personnel.
- **Vehicles:** registration with plate and license numbers, then approval or rejection by an administrator.
- **Permits:** regular (academic year) and visitor permits, zone assignment, approval, renewal.
- **Signed QR codes:** every permit carries signed text (`QrSigner.h`) so a fake permit can be detected without a server.
- **Parking zones and spaces:** student, staff and visitor zones, with a background sensor simulation (6-second cycle).
- **Violations and fines:** report, review, issue a fine, update payment status.
- **Complaints:** users submit complaints and administrators reply.
- **Security access verification:** security personnel check a permit at the gate.
- **Strict data validation:** every field is checked as soon as it is typed, and nothing repeats between two accounts
  (see below).
- **JSON persistence:** data is loaded at start-up and saved after every action.

## Project structure

```
SmartCampusParking/
├── src/                 Source code (models, managers, controllers, views, storage)
├── tests/               GoogleTest test suites
├── scripts/             generate_qr.py (QR code to SVG)
├── third_party/         nlohmann/json (single header) and a vendored pure-Python qrcode package
├── docs/                Extra notes (unique data and immediate validation)
├── smartparking_data.json   Saved data (empty at the start)
├── CMakeLists.txt
└── README.md
```

The code follows a layered design: **Models** (`User`, `Vehicle`, `ParkingPermit`, ...) →
**Managers** (business collections) → **Controllers** (application operations) → **Views** (console menus).
`JsonStorage` implements `IDataStorage` and is the only class that knows the file format.

## Requirements

- A C++17 compiler (GCC, Clang or MSVC)
- CMake 3.14 or newer
- Python 3 (only to generate QR images as SVG; the program still works without it)
- Internet access the first time you configure the project (CMake downloads GoogleTest)

## Build and run

```bash
cmake -S . -B build
cmake --build build

# run the program (start it from the project folder so it finds smartparking_data.json)
./build/SmartParking          # on Windows: build\Debug\SmartParking.exe
```

## Run the tests

```bash
ctest --test-dir build --output-on-failure
# or run the test executable directly
./build/smartparking_tests
```

The test suites cover acceptance scenarios, permit workflows, staff management, persistence
(save then load into brand-new objects), QR signatures and data validation.

## Data file

`smartparking_data.json` is the file where the program saves everything. The copy in this repository is
**empty** (no accounts, vehicles or permits), only the parking zones and spaces exist. Create your own data by
running the program and registering users, vehicles and permits.

The program reads and writes this file in the folder it is started from, so run it from the project folder.
To reset the system, delete the file; the program creates a new empty one.

> The file also stores the secret key used to sign QR codes (`qrSecret`). Do not reuse it in a real deployment.

## Data validation rules

| Data | Rule |
|------|------|
| Full name | 3 to 5 names, Arabic or English letters only |
| Phone | 11 digits, starting with 010, 011, 012 or 015 |
| National ID | exactly 14 digits |
| E-mail | valid format |
| Password | at least 6 characters with upper case, lower case, a digit and a special character |
| Vehicle plate | 1 to 3 letters followed by 1 to 4 digits (spaces and hyphens ignored) |
| License expiry | a valid future date |

Name, phone, e-mail, password, national ID, university ID, driving license, plate and vehicle license number
must be **unique across all accounts** (students, staff, visitors, administrators and security).
Each field is checked the moment Enter is pressed, and only the wrong field is asked again.
More details are in `docs/README_Unique_Data_And_Immediate_Validation.txt`.

## Generating a QR image

```bash
python3 scripts/generate_qr.py "payload text" output.svg
python3 scripts/generate_qr.py @payload.txt output.svg --quiet
```

## Notes

- Passwords are stored as plain text because this is an educational project. A real system should store a salted hash.
- Saved files created before a validation rule was added are still loaded as they are.
