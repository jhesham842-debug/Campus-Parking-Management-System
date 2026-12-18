SMART CAMPUS PARKING - UNIQUE DATA + IMMEDIATE VALIDATION
=========================================================

1) Nothing repeats between two accounts
---------------------------------------
This holds between ANY two accounts: student, university staff, visitor,
parking administrator and security personnel.

  Data                         Rule
  ---------------------------  ------------------------------------------------
  Full name (3 to 5 names)     unique; upper/lower case and extra spaces ignored
  Phone number                 unique
  E-mail                       unique; upper/lower case ignored
  Password                     unique
  National ID (users)          unique
  University ID (users)        unique
  Driving license (profile)    unique
  Vehicle plate                unique (spaces/hyphens/case ignored)
  Vehicle license number       unique (spaces/hyphens/case ignored)

Implementation: UserManager::fieldProblem and StaffManager::fieldProblem are
the only places that decide if a value is acceptable. AccountLinks.h
(linkAccountManagers) lets the user side and the staff side ask each other.
Saved files made before this rule are still loaded as they are.

2) Every wrong value is reported immediately
--------------------------------------------
Each field is checked the moment Enter is pressed (format AND duplicates).
The error message is shown at once and ONLY that field is asked again; the
fields already accepted are kept, so the person continues from where they
stopped. This is used by: user registration (student / staff / visitor),
administrator and security registration, profile update, vehicle registration.
The same rules run again once more when the account is created (safety net).

3) Note about passwords
-----------------------
Passwords are compared as they are stored. Refusing a password that another
account already uses is what was requested; be aware that it tells the person
that the password is taken. A real system would store only a hash of the password.
