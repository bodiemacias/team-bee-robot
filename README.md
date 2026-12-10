# Team BEE: ECE 118 Final Project (Fall 2026)

Autonomous robot for *Sluggy Potter and the Philosopher's Slime*.
Team: Bodie Macias (software), Ethan De Alejandro (mechanical), Ethan Buchanan (electrical).

The robot rides the perimeter tape counterclockwise, stops when its side banner sensor and right laser both see a tower, and fires without turning (the shooter faces right). Two forward lasers take the place of bumpers. After the towers it hunts the opponent with the 2 kHz beacon detector (or with the lasers alone in laser-only mode). The full design is in our final report, Sections 4 and 5.

## What's in this folder

| Folder | What it is |
| --- | --- |
| `Team BEE.X/` | Uno32 code (MPLAB X project, ECE 118 Events and Services Framework) |
| `robot_esp32/` | ESP32-C3 firmware (ESP-IDF): reads 3 VL53L1X lasers and the gyro, sends them to the Uno32 |

## Uno32 files

| File | Job |
| --- | --- |
| `RobotHSM.c` | Top-level state machine: drive out, ride the tape, tower shots, hunt. Test modes |
| `EdgeSubHSM.c` | Following the tape, corners, banner stops, the detour around an obstacle |
| `HuntSubHSM.c` | Beacon hunt: spin to the beacon, drive at it, shoot |
| `BoxSubHSM.c` | Laser-only mode: laser scan, drive to the closest object, shoot |
| `LaserEvadeSubHSM.c` | Off the tape, something within 4 in: back up, shoot, turn until clear |
| `ShootSubHSM.c` | One firing sequence: spin up, feed balls one at a time |
| `ShooterService.c` | Flywheel speed from the shot table, loader pulses |
| `TapeService.c` | Reads the 3 tape sensors every 5 ms |
| `BumperService.c` | Reads the front bumper every 5 ms |
| `EventCheckers.c` | ESP32 link, turn progress, beacon, banner and center tape thresholds |
| `Distance.c` | UART2 receive interrupt and parser for the ESP32 line |
| `Motion.c` | Gyro turns, timed fallback, stuck checks |
| `Motors.c` | L298 drive motors, PWM, wheel trim |
| `Pins.h` | Every pin, sensor threshold and feature switch |

EvadeSubHSM, FindSubHSM, ScanSubHSM, OppSubHSM and TowerSubHSM are from earlier designs and are not used by the final robot.

Almost every number you would tune is in a `// TUNE` block at the top of its file.

## Building

**Uno32:** open `Team BEE.X` in MPLAB X with the XC32 compiler and the ECE 118 libraries, build, and program the Uno32. Our MPLAB project loads the ECE 118 framework files, and `HuntSubHSM`, `BoxSubHSM` and `LaserEvadeSubHSM`, from an `ECE118` folder at `../../Downloads/ECE118/ECE118` relative to the project. Copies of those three sub-machines are in `Team BEE.X`. On another computer, re-add them and the ECE 118 files to the project from wherever they are.

**ESP32-C3:**

```
cd robot_esp32
idf.py set-target esp32c3
idf.py build flash monitor
```

Keep the robot still for 2 s after power-up while the gyro calibrates. The Uno32 waits for the ESP32's first line before it moves.

ESP32 settings worth knowing:

| Setting | File | Meaning |
| --- | --- | --- |
| `DEBUG_PRINT` | main.c | 1 = print L / C / R and the heading over USB every 250 ms |
| `I2C_SCAN_TEST` | main.c | 1 = only scan the I2C bus and print every address that answers |
| `HEADING_SIGN` | imu.c | Flip it if a right turn makes the heading go down |

At boot the USB monitor should show `laser L ok`, `laser C ok` and `laser R ok`. If one fails, the log says which step failed and which XSHUT pin it is on.

## Wiring between the boards

| ESP32-C3 | Connects to |
| --- | --- |
| GPIO6 (TX) | Uno32 X6 (UART2 RX), 115200 baud |
| GND | Uno32 GND |
| GPIO10 / GPIO8 | Laser I2C SDA / SCL (same bus as the on-board gyro) |
| GPIO3 / 4 / 5 | XSHUT of the L / C / R lasers |

The ESP32 sends `L,C,R,H` every 20 ms: three distances in mm (9999 = nothing in range) and the heading in tenths of a degree (right turn = +).

## Uno32 pins

| Pin | Connected to |
| --- | --- |
| Y12, Z3, Z4 | Left drive motor: enable (PWM), IN1, IN2 |
| Y10, Y5, Y7 | Right drive motor: enable (PWM), IN3, IN4 |
| X11 | Shooter flywheels (PWM) |
| Z6 | Loader wheel (PWM) |
| X5, V5, X8 | Tape sensors: front left, front center (analog), front right |
| V7 | Banner sensor (analog) |
| Z7 | Front bumper |
| Y11 | 2 kHz beacon detector |
| X6 | ESP32 TX |

## Main switches

| Setting | File | Meaning |
| --- | --- | --- |
| `TEST_MODE` | RobotHSM.c | 0 = full match, other numbers run one piece (below) |
| `USE_OPP` | Pins.h | 1 = beacon detector picks out the opponent, 0 = laser-only mode |
| `TOWERS_GOAL` | RobotHSM.c | Banner stops before the hunt (3) |
| `OBSTACLES_GOAL` | RobotHSM.c | Laser-only mode: objects to shoot, 2 balls each (2) |
| `USE_TRACKWIRE` | Pins.h | Track wire check before firing (off) |
| `USE_FRONT_BUMPER` | Pins.h | Front bumper as a fallback (on) |
| `DETOUR_TIMED` | EdgeSubHSM.c | Timed square detour around an obstacle on the tape (on) |

## Test modes (`TEST_MODE` in RobotHSM.c)

| Mode | What it runs |
| --- | --- |
| 1 | Gyro turns right and left, prints asked vs. got |
| 4 | Ride the tape to one tower and shoot it |
| 5 | Shooter speeds typed in the serial terminal (number = speed, f = fire one ball) |
| 7 | Sit still and print every sensor |
| 8 | Shot table check at a measured distance |
| 12 | Laser scan, shoot the closest object |
| 13, 14 | No tape needed: the detour, and lasers as bumpers |

Every state change prints over USB serial with the match time, so the serial log shows what the robot was doing before anything went wrong.
