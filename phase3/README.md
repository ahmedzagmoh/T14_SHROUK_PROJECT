# Bayline - Smart Campus Parking & Permit Management System (Phase 3)

CS251 Fundamentals of Software Engineering (Fall 2026) - Team 14  
TA: Shrouk Mahmoud

## Manual Testing (Interactive Prototype)
Run `./bayline` (or `bayline.exe`). Seeded accounts: admin, security officer and student (`20256025`); lot `L1` with 50 spaces.
Enter the menu number, then the prompted values separated by spaces or Enter.

| # | Menu | Input | Expected result |
|---|---|---|---|
| 1 | 2 Register Vehicle | `ABC1234 Toyota Corolla White` | `Registered: ABC1234 (White Toyota Corolla)` |
| 2 | 2 Register Vehicle | `bad!! Kia Rio Red` | `Error: plate format invalid ...` |
| 3 | 3 Apply for Permit | `ABC1234 L1` | `Permit created: P-100 (PENDING)` |
| 4 | 5 Gate scan (before approval) | `ABC1234 L1 ENTRY` | `DENIED permit not valid` |
| 5 | 4 Approve Permit | `P-100 1` | `Permit approved. QR: QR-P-100-ABC1234` |
| 6 | 5 Gate scan | `ABC1234 L1 ENTRY` | `ALLOWED`; menu 1 then shows `Free: 49/50` |
| 7 | 5 Gate scan | `ABC1234 L1 maybe` | `Error: direction must be ENTRY or EXIT` |
| 8 | 6 Guest Pass | `GST1234 L1` | `Guest pass created: GP-1` |
| 9 | 6 Guest Pass | `GST1234 NOLOT` | `Error: parking lot not found` |
| 10 | 7 Issue Violation | `ABC1234 0` | `Violation V-1 issued. Fine: 500 EGP` |
| 11 | 7 Issue Violation | `ABC1234 9` | `Error: violation type must be between 0 and 3` |
| 12 | 8 Pay Fine | `V-1 4111111111111111` | `Payment COMPLETED` with a receipt |
| 13 | 5 Gate scan | `ABC1234 L1 EXIT` | `ALLOWED`; free spaces back to 50 |
| 14 | 9 Export CSV | - | `users.csv`, `vehicles.csv`, `permits.csv`, `gate_logs.csv`, `violations.csv` created |

## GitHub Repository
https://github.com/REPLACE-WITH-TEAM-ACCOUNT/bayline-parking-system

## Team Members
- Ahmed Mohamed Zaghloul Dosoki (20256025)
- Ali Mohamed Mamdouh (20255020)
- Beshoy Amged Nabil (20255042)
- Abdelrahman Mahmoud Hosny (20255107)

## Architecture (MVC + SOLID)
- `models/`: Domain classes (`User`, `Student`, `FacultyStaff`, `SecurityOfficer`, `ParkingAdmin`, `Vehicle`, `ParkingLot`, `ParkingPermit`, `GuestPass`, `GateLog`, `Violation`, `Payment`) and all 8 enums from Phase 2 Section 11.
- `interfaces/`: Abstract service interfaces (`INotificationService`, `IPaymentGateway`) following ISP and DIP.
- `data/`: `BaylineStorage` in-memory repository with CSV file export.
- `controllers/`: `AuthController`, `PermitController`, `GateController`, `GuestPassController`, and `ViolationController` following SRP.
- `views/`: `ConsoleView` for menu and output rendering.
- `tests/`: Automated acceptance tests mapping to Phase 2 Section 10 (`AT-01` through `AT-16`, plus plate-format validation and the input-check fixes), 12 suites in total.

## How to Compile and Run

### Interactive Prototype (Manual Testing)
```bash
# Run from inside the phase3/ folder
g++ -std=c++17 main.cpp -o bayline
./bayline
```

### Automated Acceptance Tests
```bash
g++ -std=c++17 tests/test_acceptance.cpp -o run_tests
./run_tests
```

On Windows with Visual Studio Build Tools (Developer Command Prompt):
```
cl /std:c++17 /EHsc main.cpp /Fe:bayline.exe
cl /std:c++17 /EHsc tests\test_acceptance.cpp /Fe:run_tests.exe
```
Expected test result: `All 12 automated test suites passed.` (exit code 0).

## Validation rules worth knowing
- Plate numbers: 3-10 letters/digits, no spaces or symbols (SRS UC-03 flow 2a). All vehicle fields are mandatory.
- Parking lots: capacity must be positive; capacity can be updated by a ParkingAdmin but never below current occupancy (AT-08).

## Automated Test Setup (Bonus)
`tests/test_acceptance.cpp` uses the standard C++ `assert` macro instead of a named framework such as GoogleTest or Catch2.
It is self-contained with zero external dependencies, so it compiles and runs with a single command
(`g++ -std=c++17 tests/test_acceptance.cpp -o run_tests && ./run_tests`). It covers AT-01 to AT-16 from the SRS
(Section 10), which is well above the required minimum of 3 acceptance tests. Any failed check aborts the run with a non-zero exit code.

## Refined Design (changes from the Phase 2 Class Diagram)
Phase 2 defined the domain classes (Section 11). For the Phase 3 prototype we refined that design as follows:
- **Controllers added** (`AuthController`, `PermitController`, `GateController`, `GuestPassController`, `ViolationController`): business rules moved out of the entities so each controller has one job.
- **Storage added** (`BaylineStorage`): a single repository that owns all object collections and CSV export, so entities and controllers do not know how data is persisted.
- **Service interfaces added** (`INotificationService`, `IPaymentGateway`): the Phase 2 external actors (notifications, payment gateway) became abstractions with a console and a mock implementation.
- **View added** (`ConsoleView`) to complete MVC; `main.cpp` only wires the objects together and drives the menu.
- **Validation tightened** in the controllers: plate format, role-eligible permit types, active lots that accept the permit type, lot capacity rules.

## SOLID in this Code
- **S - Single Responsibility:** one controller per feature area; `BaylineStorage` only stores; `ConsoleView` only renders.
- **O - Open/Closed:** new user roles or notification channels are added by new subclasses/implementations without editing the controllers.
- **L - Liskov Substitution:** `Student`, `FacultyStaff`, `SecurityOfficer` and `ParkingAdmin` can be used anywhere a `User*` is expected (e.g. `applyForPermit` calls `getEligiblePermitTypes()` on any user).
- **I - Interface Segregation:** `INotificationService` and `IPaymentGateway` are small, separate interfaces.
- **D - Dependency Inversion:** `PermitController` and `ViolationController` depend on the interfaces, and the concrete `ConsoleNotificationService` / `MockPaymentGateway` are injected from `main.cpp` and the tests.

## OOP Principles
- **Encapsulation:** entity fields are private (e.g. `ParkingLot` capacity and available spaces); they change only through methods such as `updateCapacity`, which enforces the capacity rules.
- **Inheritance:** `Student`, `FacultyStaff`, `SecurityOfficer` and `ParkingAdmin` extend the abstract `User`.
- **Polymorphism:** `getRoleName()` and `getEligiblePermitTypes()` are virtual and overridden per role; services are called through their interfaces.
- **Abstraction:** `User` is an abstract class, and `INotificationService` / `IPaymentGateway` hide how notifications and payments are actually performed.
