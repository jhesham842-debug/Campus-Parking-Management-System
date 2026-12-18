SMART CAMPUS PARKING - SIGNED QR CODES (no server, no Wi-Fi needed)

WHAT THE QR CONTAINS
A small readable "permit card", signed. Any phone camera shows it as text:

  SMART CAMPUS PARKING PERMIT
  Permit ID: P1
  Type: REGULAR
  Owner: Sara Ahmed
  Plate: ABC 123
  Vehicle: Toyota Corolla (White)
  Zone: Z-STUDENT
  Issued: 2026-12-17
  Valid until: 2027-12-17 23:02 (UTC+02:00)
  SIG=843f40e9692d135ae70d83fe84809075

- Owner name, vehicle model/colour, plate, zone, issue date and expiry are readable on the phone.
  Arabic names and vehicles work (UTF-8).
- The time is the local time of the computer running the program, with its UTC offset.
- National ID, phone, e-mail and passwords are NEVER inside the QR.
- SIG is HMAC-SHA256 (first 128 bits) of every line above it, made with a secret key
  that only this program has. Editing any character, or inventing a card, makes the
  signature check fail. (QrSigner.h)

HOW IT WORKS
1. Admin approves a permit  -> the signed text is built and QR_Codes/<permit>.svg is drawn.
   (If the admin assigns the zone right after approval, the QR is re-issued with the zone.)
2. User: Dashboard -> View My Permits shows the QR in the console, the image file and the QR text.
3. Security: Scan QR Code -> paste the whole text (all lines, up to the SIG= line) or let a barcode scanner type it.
   Extra spaces, blank lines and Windows line breaks are ignored.
   The guard screen then prints the full permit and owner record from the database.
   The program checks (a) the signature, (b) that this is the permit's CURRENT QR,
   (c) APPROVED status and expiry. If a code is not accepted the guard sees why
   ("not a permit QR" / "signature NOT valid - edited or forged" / "replaced, rejected or renewed").
4. A rejected, renewed or re-issued permit no longer accepts its old QR.

THE SECRET KEY
- Created automatically the first time it is needed and saved in smartparking_data.json
  as "qrSecret", so QR codes stay valid after restarting the program.
- Keep smartparking_data.json private. Anyone who can read it can create valid QR codes.
- If you delete the key (or the file) all old QR codes stop verifying.
- Permits made by older versions (link QR or the one-line "SCP1|..." QR) get owner/vehicle text and a new
  signed card automatically at start-up.

REQUIREMENTS
- Only the QR *image* needs Python 3 (scripts/generate_qr.py, vendored library in third_party/qrcode, no pip install).
  Verification itself needs no Python, no server, no network, no firewall rule.
- The text is passed to Python through QR_Codes/<permit>.txt (UTF-8), so special
  characters can never break the command.

LIMITATION
The phone only displays the text. It cannot check the signature by itself: only the
Security menu of this program can tell a genuine code from a forged one.

TESTS
tests/QrSignatureTests.cpp (8 tests). Run: see README_Tests.txt.
