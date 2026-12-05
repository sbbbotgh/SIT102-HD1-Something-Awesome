# LiftLogic - Smart Elevator Simulation

SIT102 H1 Something Awesome project by Sahibveer Singh Atwal (2610999147).

LiftLogic is an interactive elevator simulation written in C++ with SplashKit.
It simulates a 10-floor building with 3 elevators and shows them moving on a
graphical dashboard.

## Features
- Passengers click **CALL** on their floor, then **TO** on their destination floor
- A request queue (up to 10 requests) handles passengers waiting
- The nearest idle elevator is assigned to each request
- Several elevators can work at the same time
- Each elevator moves through stages: idle, to pickup, carrying
- Live dashboard: elevator floor and status, pending and completed requests, active elevators
- Duplicate calls for a floor already queued or being picked up are ignored

## Concepts used
Structs, arrays, enums, functions, pass by reference (`&` and `const &`),
loops and control flow, [your beyond-the-unit concept].

## How to run
3. Run: `./1`

## How to use
1. Click **CALL** next to the floor you are standing on.
2. Click **TO** next to the floor you want to go to.
3. Watch the elevator come, pick you up and take you there.
4. Click the same CALL button again to cancel your selection.

## Project files
- `program.cpp` - the full program
- `screenshots/` - progress screenshots from each stage of development

## Video
[https://youtu.be/YPf8VCmlxuo]
