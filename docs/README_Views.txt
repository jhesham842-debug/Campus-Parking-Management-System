# Smart Campus Parking - Role-based Views (revised)

## Views
- MainView: User / Parking Administrator / Security Personnel.
  Staff logins allow 3 attempts; Parking Administrators also need a 2FA code.
- UserView: register (University ID, e-mail and phone are required; every missing or
  invalid field is named in the message), login (suspended accounts get a clear message), view and
  update profile, register / list / update vehicles, apply for a permit
  (Regular for students/staff, Visitor for visitors), view permits (status,
  zone, expiry, QR), renew a regular permit, fines (with unpaid total),
  complaints (subject + description), parking availability for the user's zone.
- AdministratorView (Parking Administrator): list users, review PENDING
  vehicles, review PENDING permits (approval assigns the zone for the owner's
  category), view all permits, view all violations, confirm/reject RECORDED
  violations (fine issued on confirm), manage fines, handle complaints,
  monthly report filtered by month/year.
- SecurityView: record violation (warns for unregistered plates) and view parking status.
  QR scanning, permit lookup, and vehicle-owner lookup are no longer available in the Security menu.
- ViewHelpers.h: shared input helpers, enum-to-text, date and permit formatting.

## Backend changes made to support the views (MVC clean-up)
- ID counters and object ownership moved out of the views:
  PermitManager (permit IDs, ownership, renewal, zone assignment, duplicate
  active-permit check, category rules), UserManager (owns users),
  ComplaintManager (complaint IDs).
- AccessVerificationSystem now reads permits from PermitManager (no duplicate list).
- Complaint has a subject; User has profile getters/updateProfile(...)/isActive().
- New queries: vehicles by status, update vehicle info, zone by category,
  violations/complaints counted per month, permits by owner.

## Staff accounts (no hard-coded credentials)
Parking Administrator and Security create their own
account from the main menu (Parking Administrator option 2 or Security Personnel option 3 -> "2. Register"): staff ID, name,
e-mail, password (min 6), phone. Administrators also choose their own 6-digit
2FA code. Accounts are saved in smartparking_data.json (StaffManager).
A fresh system has NO staff accounts until someone registers.

## Build
Open SmartParking.cbp in Code::Blocks, or:
  g++ -std=c++17 -Wall -Wextra -pedantic -pthread -Isrc -Ithird_party/json src/*.cpp -o SmartParking

## Still open (not view work)
- Persistence is done (README_Persistence.txt). Automated tests: see README_Tests.txt.
- ParkingSensor is not wired to any controller/view.
- PermitStatus::EXPIRED is derived for display only, never stored.
- Passwords are stored as plain text in passwordHash.
- No pending state for user registration (same for staff: anyone can self-register a staff account).

## Changes in this version
- Profile photo support was removed completely (model field, prompt, controller API,
  and JSON output). Legacy "profilePhoto" values in existing JSON files are ignored.
- The prototype does not request or upload photos/scans of national ID cards,
  driving licenses, or vehicle licenses. Existing national ID and license-number
  fields are text values only; vehicle license expiry remains a date field.
- The vehicle license image was already removed completely (field, prompt, storage).
  Old data files that still contain "licenseImage" load normally; the value is ignored.
- Registration asks for the phone number and reports each problem by name
  (RegistrationData / RegistrationResult, UserManager::registerAccount).
- Vehicle registration names the missing fields (VehicleManager::findMissingFields).
- A permit application needs a selected vehicle (PermitApplyResult::NO_VEHICLE_SELECTED).
- Parking availability for the user's zone, with the "no spaces available"
  notification, comes from ParkingManager::getAvailabilityFor; sensor readings enter
  through ParkingManager::receiveSensorData (ParkingSensor).
- User-facing texts for vehicle registration and permit applications are in
  Messages.h/.cpp, shared by the console and the automated tests.


AUTOMATIC PARKING SENSOR SIMULATION
-----------------------------------
The application runs a background-only software simulation (not real hardware).
Each parking space has a deterministic Sensor ID (SEN-<space ID>) and belongs
to its configured zone. Every six seconds, active simulated sensors may report
a vehicle arrival/departure; rare simulated outages mark the space OUT_OF_SERVICE
and exclude it from the available count. Offline sensors may recover automatically.
The Parking Administrator can use option S to monitor sensor IDs, sensor states,
space states, and per-zone totals; manual status editing is not offered.
Sensor/space status and last-update timestamps are stored in smartparking_data.json
and restored on startup. Availability is recalculated from the individual spaces.
All screens label the values as SIMULATED SENSOR DATA - NOT REAL HARDWARE.
