# LFR-homemadePCB-16ch-ir-sensor

Autonomous Line Follower Robot (LFR) built with custom homemade single-sided PCBs (etched via toner transfer, FeCl3, NaOH, and acetone), a 16-channel IR sensor array with multiplexing, and PID control firmware.

## Overview

This project documents the hardware design, chemical PCB fabrication, assembly, and firmware for a competition-style line follower robot. Both the 16-channel IR sensor array and the main controller board were fabricated at home alongside supporting schematics, Gerber archives, and calibration sketches.

| Build View | Image |
| :--- | :--- |
| Scale & Top Layout | ![Scale with Arial View](media/BOT-pics/scale-with-arial-view.jpg) |
| 16-Ch IR Array | ![IR Sensors](media/BOT-pics/ir-sensors.jpg) |
| Ground Clearance | ![Ground Clearance](media/BOT-pics/ground-clearance.jpg) |

## Components

See [`hardware/components-name.txt`](hardware/components-name.txt) for the plain-text list.

* **Microcontroller:** Arduino Micro
* **Motor Driver:** Dual DC motor driver module (TB6612FNG)
* **Sensors:** 16-channel IR reflective sensor array (TCRT5000) + multiplexer module (CD74HC4067)
* **Display & UI:** 0.96" I2C OLED display module, piezoelectric buzzer, 3x tactile push buttons, slide switch
* **Comms & Storage:** HM-10 BLE Bluetooth module, MicroSD card module
* **Drive & Power:** 2x 25GA 12V 600 RPM gear motors, LiPo battery, DC-DC boost converter, XT60 connector
* **Custom PCBs:** Homemade IR array PCB (`PERANNEX`) and controller PCB (`LFR 4.2.1`)

## Homemade PCB Fabrication

| Stage | Photo | Notes |
| :--- | :--- | :--- |
| 1. Etching (Prep / Bath) | ![Etching 1](media/Handmade/etching-01.png) | Surface prep and bath setup |
| 2. Etching (Active) | ![Etching 2](media/Handmade/etching-02.png) | Copper etching in progress |
| 3. Etching (Complete) | ![Etching 3](media/Handmade/etching-03.png) | Etched copper traces |
| 4. Drilling | ![Drilling](media/Handmade/Drilling.png) | Hole drilling |
| 5. Soldering | ![Soldering](media/Handmade/soldering.png) | Component assembly and soldering |

> **Safety note:** Handle FeCl3, NaOH, and acetone with gloves, eye protection, and ventilation, and dispose of chemical waste according to local rules.

## Repository Structure

* `firmware/LFR_Code/LFR_4.3.7.ino` — Main LFR control sketch
* `firmware/Calibrations/` — Sensor calibration sketches (`sensor_reading_1`, `sensor_reading_2_Display`)
* `hardware/components-name.txt` — Component names list
* `hardware/PCB/` — PCB layout PDFs (`PCB_PCB_LFR-4.3-ir-array_2025-11-10.pdf`, `PCB_PCB_LFR-4.3-controller-board_2025-11-10.pdf`)
* `hardware/Schematic/` — Schematic PDFs, board info PNGs, and `Gerber files of the two boards` (ZIP archives for IR array and buck-boost controller)
* `media/BOT-pics/` — Assembly, PCB, clearance, and scale photos
* `media/Handmade/` — PCB etching, drilling, and soldering photos

## Credits & Contributors

* **Mahi Montasir Mahmud** — PCB design, etching, hardware
* **Mehreen Mokaddas** — Integration, firmware