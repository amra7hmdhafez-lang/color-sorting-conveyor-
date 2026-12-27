# PLC and Arduino Color-Sorting Conveyor

Color sorting on a conveyor belt with a pivoting gate, built twice: once on an Arduino UNO, once on an industrial PLC bench (LS Master-K120S). Same frame, same sensors, different controller.

**Demonstration video:** https://youtu.be/hfknOPmOq8s

---

## How it works, PLC version

Boxes ride a DC-motor conveyor past a sensor station placed 28 cm before a pivoting sorting gate.

1. The FC-51 infrared sensor detects that a box has arrived.
2. The belt pauses for 100 ms while the TCS3200 color sensor, set to 2% frequency scaling on the Clear channel, sends pulses to the controller.
3. White boxes produce a high pulse count (20 or more) and pass straight through to the white bin.
4. Black boxes produce a low pulse count (under 20) and the gate swings 50 degrees, diverting them into the black bin.
5. Two limit switches confirm the gate position: home at 0 degrees and divert at 50 degrees.

The classes differ between the two builds: the PLC version separates black from white by pulse count, while the Arduino version separates red from green using fixed RGB windows. The mechanism and the sequence are otherwise the same.

The TCS3200 and FC-51 run at 5 V while the PLC inputs run at 24 V, so both sensor signals pass through PC817 optocouplers with 220 ohm current-limiting resistors. That gives full galvanic isolation between the sensor rail and the PLC rail.

## Safety and fault handling

- Normally closed latching emergency stop, cleared only by a deliberate manual reset.
- Automatic and Manual mode selection, with jog buttons interlocked so the gate cannot be driven into a limit switch.
- A 5 second conveyor jam timer.
- A 3 second gate timeout timer.

## The two implementations

| | PLC version | Arduino version |
|---|---|---|
| Controller | LS Master-K120S (K7M-DRT30U), 18 DC inputs, 12 outputs, built-in high-speed counters | Arduino UNO R3 |
| Color sensing | TCS3200 into HSC channel 3 (P0003), pulse count stored in D0020 | TCS3200 pulse frequency read by the MCU |
| Sequence logic | GRAFCET steps 0 to 6 held in D0010, programmed in KGL-WIN | State machine sketch with a PD speed loop, see `02_Arduino/` |
| Gate drive | L298N driven through HL-54 relay module | L298N driven directly from the MCU |
| Conveyor motor | GA25-370 DC gear motor | GA25-370 DC gear motor |
| Mechanical frame | Same SolidWorks frame | Same SolidWorks frame |

Both versions share the same mechanical design in `03_CAD/`, so the frame, belt and gate are identical between them. The Arduino build came first, as the Introduction to Mechatronics project. The PLC build is the same machine with an industrial controller, which is what makes the two worth keeping side by side.

## Bill of materials

| Component | Model / rating | Role |
|---|---|---|
| PLC controller | LS K7M-DRT30U | Main controller, 18 inputs, 12 outputs, HSC channel 3 |
| Color sensor | TCS3200, 5 V, 2% scaling | Pulse rate depends on box color |
| Presence sensor | FC-51 IR, 5 V | Detects a box at the reading station |
| Optocouplers | 2x PC817 with 220 ohm | Isolates and shifts 5 V sensor signals to 24 V PLC inputs |
| Relay module | HL-54, 4 channel, 5 V | Active-LOW relays that send 5 V to the L298N |
| Motor driver | L298N H-bridge | Drives the conveyor (channel A) and the bidirectional gate (channel B) |
| Conveyor motor | GA25-370 DC gear motor | Moves the belt forward |
| Gate motor | Yellow TT DC gear motor | Rotates the gate between 0 and 50 degrees |
| Limit switches | 2x micro switch, NO | Confirms gate home and divert positions |
| Power supply | S-50-24 with LM2596S | 24 V for the PLC, 8 V for the L298N, 5 V logic |
| Pull-downs | 1 kohm, 4.7 kohm | Holds L298N inputs at 0 V when the relays are open |

Photos of the parts as bought are in `07_Component_Photos/`.

## I/O allocation, LS Master-K120S bench

| Signal | Type | LS K120S | S7-1200 | Role |
|---|---|---|---|---|
| Start_PB | DI | P0000 | %I0.0 | NO button, starts the system |
| Stop_PB | DI | P0001 | %I0.1 | NO button, stop |
| E_Stop_NC | DI | P0002 | %I0.2 | NC emergency stop, latches M0010 |
| Color_HSC | HSC | P0003 | %IW64 | TCS3200 through PC817 #1 |
| Presence_IR | DI | P0008 | %I0.3 | FC-51 through PC817 #2 |
| Gate_Home_LS | DI | P0009 | - | Limit switch at 0 degrees |
| Gate_Divert_LS | DI | P000A | - | Limit switch at 50 degrees |
| Mode_Auto_Sel | DI | P000B | %I0.5 | 1 = Auto, 0 = Manual |
| Fault_Reset_PB | DI | P000C | %I0.6 | Clears E-Stop and faults |
| Man_Conv_Jog | DI | P000D | - | Manual belt jog |
| Man_Gate_CW | DI | P000E | - | Manual gate jog, interlocked |
| Man_Gate_CCW | DI | P000F | - | Manual gate jog, interlocked |
| Gate_CW | DO | P0040 | %Q0.1 | HL-54 In1 to L298N IN3 |
| Gate_CCW | DO | P0041 | - | HL-54 In2 to L298N IN4 |
| Conveyor_M1 | DO | P0047 | %Q0.0 | HL-54 In3 to L298N IN1 |
| Lamp_Green | DO | P0048 | %Q0.3 | 220 V AC pilot lamp, running |
| Lamp_Red | DO | P0049 | %Q0.4 | 220 V AC pilot lamp, stopped |
| Lamp_Amber | DO | P004A | - | 220 V AC pilot lamp, fault |

The bench was shared with another team, so the wiring deliberately leaves their pins (P0004 to P0007, P0042, P0044 to P0046) untouched and only shares the panel buttons and the pilot lamp common.

## Repository layout

```
01_PLC/          TIA Portal V16 project (zipped), Factory I/O scene, KGL-WIN project
02_Arduino/      Arduino sketch (ColorSorter_Arduino.ino) and pin map
03_CAD/          SolidWorks parts, assemblies, drawings and DXF for the conveyor and gripper, zipped
04_Docs/         Full project report, presentation, wiring reference
05_Simulation/   Offline 3D digital twin workbenches, open in any browser
06_Media/        Bench close-up and CAD assembly clips
07_Component_Photos/  Reference photos of the parts
```

`05_Simulation/3D_Digital_Twin_Workbench.html` is a self-contained interactive 3D model of the LS K7M-DRT30U wiring bench. It needs no server and no internet connection, just open the file.

## Verification path

The control logic was tested in four stages before it ever touched the physical bench:

1. LogixPro ladder simulation.
2. CADe_SIMU electrical schematic simulation.
3. The offline 3D workbench in `05_Simulation/`.
4. Siemens TIA Portal V16 with Factory I/O, using the S7-1200 addresses in the table above.

Only then was it downloaded to the LS Master-K120S with KGL-WIN V3.66 and run on the real conveyor.

## Known limitations

- Color classification is a fixed threshold on a pulse count, so it is sensitive to ambient light and to the distance between the sensor and the box.
- The gate is driven by a DC gear motor with limit switches rather than a stepper, so positioning depends on those switches.
- Only two classes are separated. A third color would need a second threshold band.

## Course

Process Control and Applications (M1491), December 2026.

Team 5: Amr Ahmed Hafez, Mohamed Ahmed Mohamed, Mohamed Roshdy Rashad, Nadia Mokhtar Mahmoud, Youmna Medhat El-Saied.

Advisors: Dr. Amro Shafik, Eng. Mohamed Nasir.
