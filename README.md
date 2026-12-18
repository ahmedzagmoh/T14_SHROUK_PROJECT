# Bayline - Smart Campus Parking & Permit Management System

CS251 Fundamentals of Software Engineering (Fall 2026) - Team 14
TA: Shrouk Mahmoud

Bayline manages campus parking: vehicle registration, parking permits with QR codes,
gate entry/exit validation, guest passes, violations and fine payment.

## Repository layout
| Folder | Contents |
|---|---|
| `phase1/` | SRS Phase 1 (PDF) |
| `phase2/` | SRS Phase 2 (PDF + DOCX), draw.io diagram sources (`drawio/`) and exported images (`png/`) |
| `phase3/` | C++17 code prototype (MVC + SOLID), automated acceptance tests and build instructions |

## Quick start
```bash
cd phase3
g++ -std=c++17 tests/test_acceptance.cpp -o run_tests && ./run_tests
g++ -std=c++17 main.cpp -o bayline && ./bayline
```
Repository: https://github.com/REPLACE-WITH-TEAM-ACCOUNT/bayline-parking-system

See [`phase3/README.md`](phase3/README.md) for architecture and details.

## Team
- Ahmed Mohamed Zaghloul Dosoki (20256025)
- Ali Mohamed Mamdouh (20255020)
- Beshoy Amged Nabil (20255042)
- Abdelrahman Mahmoud Hosny (20255107)
