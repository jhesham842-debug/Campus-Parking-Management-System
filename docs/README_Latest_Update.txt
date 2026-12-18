SMART CAMPUS PARKING - LATEST UPDATE
====================================

Parking capacity
----------------
The default campus configuration now contains 20 spaces:
- Student Zone (Z-STUDENT): ST-01 through ST-10 (10 spaces)
- Staff Zone (Z-STAFF): SF-01 through SF-05 (5 spaces)
- Visitor Zone (Z-VISITOR): V-01 through V-05 (5 spaces)

Each ParkingSpace generates a deterministic unique Sensor ID in the form
SEN-<space-id>. Existing saved JSON files remain compatible: matching old
space states are restored, and newly added spaces start as AVAILABLE.

Immediate staff/admin registration validation
----------------------------------------------
Staff registration validates each field immediately after Enter, before asking
for the next field. In particular:
- Phone must contain exactly 11 digits and start with 010, 011, 012, or 015.
- Invalid phone values show the error immediately and re-prompt only for phone.
- Duplicate staff IDs and e-mails are checked during their respective fields.
- E-mail duplication across user and staff accounts is checked during e-mail
  entry, not deferred until the registration is submitted.
- For Parking Administrators, a phone already used by a user account is
  checked during phone entry.
- Name, password, and 2FA format are also checked field-by-field.

The business-layer validation in StaffManager remains enabled as a second
safety check. This is a console application, so the immediate message appears
right after the user presses Enter on the field, not while individual keys are
typed.

Build
-----
Compatible with C++17 / Code::Blocks / MinGW. The project was compiled with:
  g++ -std=c++17 -Wall -Wextra -pedantic -Isrc -Ithird_party/json src/*.cpp -pthread -o SmartParking
A smoke test also confirmed that an invalid 10-digit admin phone is rejected
immediately, the phone prompt is repeated, and registration proceeds only
when a valid 11-digit phone is entered.
