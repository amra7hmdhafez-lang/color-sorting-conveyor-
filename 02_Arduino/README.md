# Arduino version

The same conveyor, the same frame, the same sensors, a different brain. This build was the Introduction to Mechatronics (M1392) version of the machine. The Process Control (M1491) version in `../01_PLC/` reuses the identical mechanical design and swaps the controller for an LS Master-K120S PLC.

## What the sketch does

A state machine (`WAIT_IR`, `RUN`, `STOP_GREEN`, `STOP_RED`, `SERVO1`, `SERVO2`) runs the cycle:

1. Belt stopped, waiting for the FC-51 IR sensor to go LOW.
2. On detection, `readColor()` takes a TCS3200 reading on the red and green channels and classifies the box into a fixed RGB window.
3. The encoder counter is zeroed and the belt runs a fixed distance of 1470 pulses.
4. The belt decelerates and stops, then the two servos swing to drop the box into the red or green bin.
5. Both servos return home and the system goes back to waiting.

Motor speed is closed loop: an encoder interrupt counts position, and a PD controller (`kp = 1.2`, `kd = 0.02`) drives the L298N through `analogWrite` on the PWM pin, with a trapezoidal ramp up to `maxSpeed` and a proportional deceleration over the last 400 pulses.

The servos are driven by software PWM on plain digital pins, not by the Servo library, so they hold position without a timer conflict.

## Pin map

| Signal | Arduino pin |
|---|---|
| TCS3200 S0 | 4 |
| TCS3200 S1 | 5 |
| TCS3200 S2 | 8 |
| TCS3200 S3 | 12 |
| TCS3200 OUT | 13 |
| FC-51 IR output | A1 |
| Red indicator LED | A2 |
| Green indicator LED | A0 |
| Encoder channel A | 2 (interrupt) |
| Encoder channel B | 3 |
| L298N PWM | 6 |
| L298N IN1 | 7 |
| L298N IN2 | 11 |
| Servo 1 | 9 |
| Servo 2 | 10 |

S0 is driven HIGH and S1 LOW, which sets the TCS3200 output scaling to 20 percent. Color is read on the red channel (S2 and S3 LOW) and the green channel (S2 and S3 HIGH) by timing the output pulse with `pulseIn`.

## Tuning constants

| Constant | Value | Meaning |
|---|---|---|
| `TARGET_PULSES` | 1470 | Belt travel from the sensor to the sorting point |
| `maxSpeed` | 120 | Top PWM value for the speed loop |
| `acceleration` | 0.5 | Ramp per control loop |
| `decelDistance` | 400 | Pulses over which the belt slows down |
| Color window, red | R 40 to 300, G 120 to 550 | Measured under the project lighting |
| Color window, green | R 130 to 360, G 90 to 250 | Measured under the project lighting |

The color windows are light dependent. If the machine is moved to a different room, re-measure them.

## Parts

Arduino UNO R3, GA25-370 encoder motor, L298N driver, FC-51 IR module, TCS3200 board, two MG90S servos, 12 V 3.3 A supply, breadboard, jumper wires, GT2 16T pulleys and a 160 mm GT2 belt. Photos of the parts are in `../07_Component_Photos/`.
