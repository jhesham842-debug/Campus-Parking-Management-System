# Automated tests (GoogleTest)

## Run
  cmake -S . -B build
  cmake --build build
  ctest --test-dir build --output-on-failure      (or: ./build/smartparking_tests)
GoogleTest v1.14.0 is downloaded by CMake the first time (internet needed once).
Without CMake, if GoogleTest is installed on your machine:
  g++ -std=c++17 -Isrc -Ithird_party/json tests/*.cpp $(ls src/*.cpp | grep -v main.cpp) -lgtest -lgtest_main -pthread -o tests_run

## Acceptance tests (tests/AcceptanceTests.cpp) - taken from Section 10
The suite name of every test is the Section 10 test ID, so each result in the
test report can be traced back to the Acceptance Test Plan.

| Section 10 ID | Requirement | Scenario                                   | Tests |
|---------------|-------------|--------------------------------------------|-------|
| TC-01 | FR-01 | User registration (student, staff, visitor); every required field is validated and named in the message | 5 |
| TC-05 | FR-05 | Vehicle registration: up to two vehicles, missing fields, third vehicle (maximum limit), duplicate plate | 4 |
| TC-09 | FR-09 | Permit application with an approved vehicle -> Pending; no vehicle selected -> rejected, nothing created | 3 |
| TC-17 | FR-17 | Live availability of the user's zone, sensor data, "no spaces available" notification | 3 |
| TC-25 | FR-25 | Scan a QR code at the gate; unknown QR is "not recognized" and never authorizes entry | 3 |

Not covered on purpose: the "unsupported file format" and "license image" parts
of TC-05 (the prototype has no file upload), and the physical scanning device of
TC-25 (the QR text is passed straight to the system).

## Other tests (not Section 10)
- tests/WorkflowTests.cpp     : end-to-end scenarios (permit flow to the gate, violation -> fine ->
                                paid, staff accounts after a restart, one e-mail = one account,
                                compact administrator permit list without QR text).
- tests/StaffManagerTests.cpp : duplicate id/e-mail, weak password, bad e-mail, bad 2FA.
- tests/PersistenceTests.cpp  : full save/load round trip, damaged file backup.
- tests/QrSignatureTests.cpp  : signed QR codes (8 tests): same data -> same code, tampered/old codes rejected,
                                old-style link QR upgraded, clear reason shown to the guard.
- tests/ValidationTests.cpp   : Validation (14 tests: names, Egyptian phone / national id, e-mail, password,
                                plates, license expiry, and "nothing repeats": name, phone, e-mail, password,
                                national id, university id, driving license, vehicle license, plate;
                                field-by-field checks used while typing) and VehicleUpdate (1 test:
                                the user can change only the license expiry of their own vehicle).
- RenewalWorkflow (in tests/WorkflowTests.cpp): a regular permit renewal waits for the administrator
                                and the renewal request is saved and restored after a restart.
- tests/TestSystem.h          : builds a fresh, empty system for every test.

## Total: 52 automated tests (all passing)
TC01 5 | TC05 4 | TC09 3 | TC17 3 | TC25 3 | QrSignature 8 | Validation 14 | WorkflowTests 6 |
RenewalWorkflow 1 | PersistenceTests 2 | StaffManagerTests 2 | VehicleUpdate 1
