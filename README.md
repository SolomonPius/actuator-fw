# QDD Robot Joint Actuator 🚧

**Work in progress.** A low-cost, 3D-printed **quasi-direct-drive (QDD) actuator** for a humanoid-style robot joint: a brushless gimbal motor driving an 8:1 planetary gearbox, run with field-oriented control (FOC) on an ESP32.

This is phase 1 of a longer build toward a **3-DOF robot arm with a gripper**. I'm documenting it as I go: what's designed, what's tested, and what's still open.

**📐 [View the full CAD in Onshape](https://cad.onshape.com/documents/fc4e23f53f5c7eb01f729ced/w/ae8992abcc9a3679e16595ab/e/34bece03c6b4c479c8ff6cbf)** (opens in your browser, no account needed)

<p align="center">
  <img src="docs/media/explode.gif" alt="Exploded view of the actuator in Onshape" width="560">
</p>

---

## Status (December 2026)

| | Stage |
|---|---|
| ✅ | Gearbox and output stage designed in Onshape |
| ✅ | Animated assembly: gear mesh and 8:1 ratio checked through a full rotation |
| ✅ | Motor housing drafted, parametric so it updates once the motor is measured |
| ✅ | Bench test rig designed: 250 mm test link, table-clamp stand, electronics tray, weight hanger |
| ✅ | Printer tolerance coupons printed; D-shaft / hub fit tuned |
| ✅ | Firmware for all three bring-up tests written and compiling |
| ⏳ | Electronics, bearings and fasteners on order |
| ⬜ | Bearing, nut and self-tap fit tests, then final tolerances |
| ⬜ | Encoder (AS5600) mount, once the motor is in hand |
| ⬜ | Print and assemble v1 |
| ⬜ | Hardware bring-up: open loop → encoder → closed-loop position control |
| ⬜ | Bench tests: backlash, holding torque, step response |

> **Nothing here has run on hardware yet.** Numbers below marked *estimate* are design calculations, to be replaced with measurements.

---

## Design

<p align="center">
  <img src="docs/media/gears.gif" alt="Planetary gear set turning in the Onshape assembly" width="360">
  &nbsp;&nbsp;
  <img src="docs/media/exploded-stack.jpg" alt="Side view of the exploded actuator stack" width="230">
</p>

| | |
|---|---|
| **Motor** | iPower GM5208-24 brushless gimbal motor: 24N22P (11 pole pairs), Ø59.5 × 31.2 mm, hollow shaft |
| **Reduction** | Single-stage planetary, **8:1** (ring fixed, sun in, carrier out) |
| **Gears** | 12T sun, 3 × 36T planets, 84T ring; module 1, 25° pressure angle, 15 mm face width |
| **Output** | Ø8 shaft on the carrier, supported by two 608-2RS bearings in the front lid; D-flat hub clamped by an M3 |
| **Planets** | 623ZZ bearings on M3 pins clamped between two carrier plates |
| **Driver** | SimpleFOC Mini (DRV8313), voltage-mode FOC |
| **Encoder** | AS5600 12-bit magnetic encoder (I2C) on the motor shaft |
| **Controller** | ESP32 DevKit |
| **Power** | 12 V supply |
| **Material** | PETG, printed on a Bambu Lab P1S |
| **Output torque** | ~1–1.5 N·m *(estimate; the motor, not the gears, is the limit)* |

### Why quasi-direct drive?
A low gear ratio keeps the joint **backdrivable**: you can push the arm by hand and the motor feels it. That makes the joint safer around people, tolerant of impacts, and well suited to torque and impedance control, which is why legged and humanoid robots (MIT Mini Cheetah and others) use QDD actuators. 8:1 is enough to multiply the gimbal motor's torque without losing that transparency.

### Design decisions
- **Tooth counts.** 12 + 84 = 96 divides evenly by 3, so three planets can be spaced at 120° and still mesh: (Z<sub>sun</sub> + Z<sub>ring</sub>) / N = 32.
- **Planet tip trimming.** Planet tips are trimmed to Ø37.5 to guarantee tip-to-root clearance against the internal ring.
- **Bearing loading.** Small bosses on the carrier plates touch only the 623 **inner rings**, so clamping the M3 pins never pinches the bearings. The same idea is used on the output shaft: a shoulder, a spacer and the hub clamp only the 608 inner rings.
- **Tolerances from coupons, not guesses.** Printed test coupons set the real fits. A D-bore drawn at Ø8.1 was loose on a Ø7.9 shaft, so the hub now uses a **Ø7.9 bore with the flat at 3.15 mm**, which is snug with no rotational play. Bearing-pocket and self-tap coupons are waiting on hardware.
- **Parametric motor interface.** The motor housing and sun flange are driven by variables (bolt circles, hole count, motor height), so measuring the real motor only means updating three numbers.

<details>
<summary><b>Section views</b> (output bearing stack and motor housing)</summary>

<p align="center">
  <img src="docs/media/section-output.jpg" alt="Section through the output shaft, 608 bearings and hub" width="640"><br>
  <em>Output side: carrier shaft through two 608 bearings in the lid, spacer between them, D-flat hub on top.</em>
</p>
<p align="center">
  <img src="docs/media/section-housing.jpg" alt="Section through the motor housing and sun flange" width="640"><br>
  <em>Motor side: sun gear on a Ø9 shaft and flange that bolts to the motor's rotor; the housing encloses the motor.</em>
</p>
</details>

---

## Firmware

Built with **PlatformIO** (Arduino framework) and **[SimpleFOC](https://simplefoc.com)**. Each bring-up stage is its own PlatformIO environment, so switching tests is one click with no copy-pasting.

| Environment | What it checks | Success looks like |
|---|---|---|
| `open_loop` | Wiring, driver and motor; no encoder | Motor spins smoothly; `T5` sets 5 rad/s |
| `encoder_test` | AS5600 wiring and magnet placement; no motor | Angle rises ~6.28 rad per turn and keeps counting past one turn |
| `closed_loop` | Motor + encoder position control | `O90` moves the output to 90°; target and actual overlap in Teleplot |

```bash
pio run -e closed_loop                 # build
pio run -e closed_loop -t upload       # flash
pio device monitor                     # serial monitor (115200)
```

### Serial commands

| Command | Environment | Effect |
|---|---|---|
| `T5` / `T-5` / `T0` | `open_loop` | Target velocity at the motor (rad/s), reverse, stop |
| `L4` | `open_loop` | Voltage limit (V) |
| `O90` | `closed_loop` | Move the **output** to 90° (gear ratio handled in firmware) |
| `MAP15`, `MVP0.3`, `MVI20` | `closed_loop` | Tune angle P, velocity P and velocity I live |

Telemetry is printed in [Teleplot](https://marketplace.visualstudio.com/items?itemName=alexnesnes.teleplot) format (`>name:value`) at 50 Hz, for live plots in VS Code.

### Wiring

<p align="center">
  <img src="docs/media/actuator-wiring-v1.png" alt="Breadboard wiring diagram: ESP32, SimpleFOC Mini, AS5600 encoder, gimbal motor and 12 V supply" width="760">
</p>

Drawn in [Cirkit Designer](https://www.cirkitdesigner.com); editable source: [`docs/wiring/actuator-wiring-v1.ckt`](docs/wiring/actuator-wiring-v1.ckt). The ESP32 straddles two half-size breadboards so both pin rows stay reachable; 12 V and the motor phases go straight to the driver, never through the breadboard.

| SimpleFOC Mini | ESP32 | | AS5600 | ESP32 |
|---|---|---|---|---|
| IN1 | GPIO 25 | | VCC | **3.3 V** |
| IN2 | GPIO 26 | | GND | GND |
| IN3 | GPIO 27 | | SDA | GPIO 21 |
| EN | GPIO 14 | | SCL | GPIO 22 |
| GND | GND | | DIR | GND |

12 V goes to the Mini's power terminals; the three motor phases go to M1–M3 in any order (FOC alignment sorts out the direction at start-up).

### Toolchain note
SimpleFOC 2.4.0 requires Arduino-ESP32 3.x, which didn't build cleanly with the current PlatformIO platforms. This project pins **`espressif32 @ ^6.9.0` + `Simple FOC @ 2.3.3`**, which builds and covers everything needed here (voltage-mode FOC, I2C magnetic sensor, Commander).

---

## Repository layout

```
actuator-fw/
├── platformio.ini        # shared settings + one env per test
├── src/
│   ├── open_loop/        # stage 1: spin the motor without feedback
│   ├── encoder_test/     # stage 2: read the AS5600
│   └── closed_loop/      # stage 3: position control
├── docs/media/           # renders, animations, wiring diagram
└── docs/wiring/          # editable wiring diagram (Cirkit Designer)
```

CAD lives in Onshape: **[QDD Robot Joint Actuator v1](https://cad.onshape.com/documents/fc4e23f53f5c7eb01f729ced/w/ae8992abcc9a3679e16595ab/e/34bece03c6b4c479c8ff6cbf)** (actuator parts, assembly, bench parts and fit coupons).

---

## Roadmap

1. **Actuator v1** (now): design, build, bring-up
2. **Test bench**: backlash, holding torque vs. lever arm, step response, repeatability
3. **Rigour**: GD&T drawings, FEA on the printed parts, actuator v2
4. **Gripper and 2–3 joint arm**
5. **Learning-based control**: simulation (MuJoCo) and sim-to-real

---

**Solomon Pius**, Robotics Engineering, University of Toronto · [Portfolio](https://solomonpius.github.io) · [LinkedIn](https://www.linkedin.com/in/solomon-pius/)
