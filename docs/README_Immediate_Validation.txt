SMART CAMPUS PARKING - IMMEDIATE INPUT VALIDATION UPDATE

What changed
------------
The console input helpers now support field-by-field validation. A field that
fails validation is requested again immediately; previously accepted values
remain in local variables and are not re-entered.

Updated interactive flows include:
- User registration: account type, user ID, full name, national ID, university
  ID/department, email format/duplicate user email, phone format, password,
  and visitor details.
- Staff registration: staff ID, full name, email format/staff duplicate,
  password, phone format/admin duplicate, and 2FA code.
- User profile updates: phone and national ID format/profile validation.
- Vehicle registration and update: required fields, plate format/duplicate,
  and license expiry date.
- Permit application: vehicle ownership/approval and academic-year format.
- Permit renewal: permit ownership/type and academic-year format.
- Complaint submission: subject and description minimum lengths.
- Administrator workflows: menu decisions, rejection reasons, complaint
  responses, fine/complaint IDs, and report month/year.
- Security workflows: QR input, plate format, violation description, and menu
  choices.
- Main/user/admin/security menu selections now re-prompt for invalid choices.

Implementation
--------------
ViewHelpers.h provides readValidated(), readOneOf(), and readMenuChoice().
The validation is performed in the console view immediately after Enter.
Business-layer validation remains in place as a second safety check; this is
intentional and should not be removed.

Build with MinGW
----------------
From the project folder:
  cmake -S . -B build -G "MinGW Makefiles"
  cmake --build build
  ctest --test-dir build --output-on-failure

Verification performed for this update
---------------------------------------
All project .cpp translation units passed g++ -std=c++17 -fsyntax-only.
The complete application also linked successfully with MinGW-compatible g++.
GoogleTest was not available in the editing environment, so the GoogleTest
suite was not re-run here. Run the CTest command above on the Windows machine.

Notes
-----
The existing validation rules in Validation.h were reused. This update does
not alter or delete existing GoogleTest source files. Some business rules that
require cross-account manager lookups are still enforced by the business layer
when the final operation is submitted; if you want every cross-manager
uniqueness rule to be checked during field entry, those manager APIs should be
exposed through the controllers in a separate focused change.

REAL QR CODE GENERATION
-----------------------
When a permit is approved, the system now keeps the existing QR payload
(e.g. QR-P-1001) for the security scanner and also creates a real, scannable
SVG QR image under QR_Codes/<permit-id>.svg. The SVG can be opened in a browser
or image viewer and scanned with a phone camera.

QR generation uses the vendored pure-Python `qrcode` package in third_party;
no pip installation and no Pillow dependency are required. Python 3 must be
installed and available as `python` (or `py -3` on Windows). The generator is
`scripts/generate_qr.py`. If an image is missing, run from the project folder:

    python scripts/generate_qr.py QR-P-1001 QR_Codes/P-1001.svg

The QR payload remains the permit's QR string so existing persistence and
security verification behavior remains compatible. Scanning via the console
still means entering/pasting the decoded QR text; camera-based scanning is not
part of this console application.
