# Intelligent Women's Safety System
### One-Touch SOS • Network-Based Location Alerts • Remote Cancellation

![Platform](https://img.shields.io/badge/Platform-LPC2148%20ARM7-blue)
![Modem](https://img.shields.io/badge/Modem-SIMCom%20A7670C-orange)
![Language](https://img.shields.io/badge/Language-Embedded%20C-orange)
![IDE](https://img.shields.io/badge/IDE-Keil%20%C2%B5Vision-green)
![Status](https://img.shields.io/badge/Status-Educational%20Prototype-brightgreen)

A smartphone-independent emergency alert prototype built with the **LPC2148 (ARM7TDMI-S)** microcontroller and a **SIMCom A7670C 4G modem**. Holding a dedicated SOS switch starts an alert session: the device obtains an approximate cellular-network location, sends SMS alerts with an RTC timestamp and map link to saved contacts, and places a voice call. Periodic updates continue until the session is stopped through an authenticated SMS command or local PIN-protected cancellation.

> **Safety note:** This is an educational embedded-systems prototype, not a certified personal-safety or life-safety product. Cellular location can be inaccurate or unavailable, SMS delivery is not guaranteed, and the system cannot guarantee that assistance will arrive. Do not rely on it as the sole emergency-safety measure.

## Contents

- [Project Overview](#project-overview)
- [Features](#features)
- [Hardware and Software](#hardware-and-software)
- [Pin Mapping](#pin-mapping)
- [Circuit Connections](#circuit-connections)
- [Getting Started](#getting-started)
- [Firmware Architecture](#firmware-architecture)
- [Operating Workflow](#operating-workflow)
- [Menu and Keypad](#menu-and-keypad)
- [SMS Commands and Modem Operation](#sms-commands-and-modem-operation)
- [EEPROM Storage](#eeprom-storage)
- [Test Checklist](#test-checklist)
- [Troubleshooting](#troubleshooting)
- [Project Structure](#project-structure)
- [Technical Specifications](#technical-specifications)
- [Limitations and Future Work](#limitations-and-future-work)
- [Author](#author)

## Project Overview

In an emergency, unlocking a phone and opening an application may take time. This project uses a dedicated hardware switch to initiate an SOS session. The LPC2148 coordinates the keypad, LCD, RTC, EEPROM and GSM modem.

| Subsystem | Purpose |
|---|---|
| LPC2148 ARM7 | Main controller and firmware execution |
| SIMCom A7670C | SMS, voice calls and cellular-network location |
| AT24C256 EEPROM | Persistent storage for contact numbers and message interval |
| RTC | Timestamp for alerts and status updates |
| 16×2 LCD | System state, clock, menu and error messages |
| 4×4 keypad | PIN entry, contact configuration and RTC/settings input |
| SW2 | SOS trigger and local cancellation hold |
| SW1 | PIN-protected configuration menu |

## Features

- **Dedicated SOS trigger:** Hold SW2 for approximately 1.5 seconds; a short press does not start an SOS.
- **Location-aware alert:** Sends a timestamp and a Google Maps link based on the modem's network-location response.
- **Voice call:** Calls the primary contact; the secondary contact is attempted according to the firmware's call flow.
- **Periodic updates:** Repeats location update SMS messages at a configurable interval.
- **Authenticated remote control:** Saved contacts can send `STOP <code>` to stop an active session or `STATUS <code>` to request status.
- **Local cancellation:** Hold SW2 for approximately 5 seconds and enter the administrator PIN.
- **Protected configuration:** SW1 opens the PIN-protected menu for contact numbers, RTC and message interval.
- **Non-volatile settings:** Contact numbers and the message interval are stored in the AT24C256 EEPROM.
- **LCD feedback:** Displays modem, EEPROM, menu and SOS status.

## Hardware and Software

### Hardware

| Component | Purpose / Notes |
|---|---|
| LPC2148 development board | ARM7TDMI-S controller; 12 MHz crystal |
| SIMCom A7670C 4G module | SIM with SMS/voice service and antenna |
| AT24C256 EEPROM | I²C storage, address `0x50` |
| 16×2 LCD | HD44780-compatible, 8-bit data interface |
| 4×4 matrix keypad | PIN and configuration input |
| Two push buttons | SW1 menu and SW2 SOS |
| Modem power supply | Separate supply capable of handling modem current peaks (approximately 2 A peak as a design allowance) |
| Pull-up resistors | I²C SDA/SCL |
| LCD potentiometer | Contrast adjustment |
| Level shifter | Use where required by the modem UART electrical levels |

### Software

- Keil µVision / MDK-ARM — firmware development and build
- Flash Magic — LPC2148 programming
- Serial terminal — modem AT-command testing

## System Block Diagram

The diagram below shows the main hardware units and how they interface with the LPC2148 controller.

```mermaid
flowchart TB
    POWER[Power Supply]
    subgraph INPUTS[Input and User Interface]
        SW2[SW2 - SOS Switch]
        SW1[SW1 - Menu Switch]
        KP[4x4 Matrix Keypad]
    end
    subgraph CONTROLLER[Main Controller]
        MCU[LPC2148 ARM7 Microcontroller]
    end
    subgraph PERIPHERALS[Connected Peripherals]
        LCD[16x2 LCD]
        RTC[RTC Module]
        EEPROM[AT24C256 EEPROM]
        MODEM[SIMCom A7670C 4G Modem]
    end
    CONTACTS[Saved Emergency Contacts]
    NETWORK[Cellular Network]
    MAP[Network Location / Map Link]

    POWER --> MCU
    POWER --> MODEM
    SW2 -->|EINT2 / P0.7| MCU
    SW1 -->|EINT3 / P0.9| MCU
    KP -->|GPIO P1.16-P1.23| MCU
    MCU -->|GPIO P0.4-P0.6 and P0.16-P0.23| LCD
    MCU <-->|I2C P0.2 / P0.3| EEPROM
    MCU <-->|RTC interface| RTC
    MCU <-->|UART0 P0.0 / P0.1| MODEM
    MODEM <-->|SMS and voice calls| NETWORK
    NETWORK --> MAP
    MODEM -->|SOS SMS / status| CONTACTS
    CONTACTS -->|STOP / STATUS SMS| MODEM
```

**Signal summary:** SW2 and SW1 provide the SOS and menu events; the keypad is used for PIN and configuration entry; the LCD displays system feedback; I²C connects the EEPROM; UART0 connects the GSM modem. The modem uses the cellular network for messaging, calls and network-based location.

## Pin Mapping

| Function | LPC2148 pin | Direction / Use |
|---|---|---|
| Modem RXD ← TXD0 | P0.0 | UART0 transmit |
| Modem TXD → RXD0 | P0.1 | UART0 receive |
| EEPROM SCL | P0.2 | I²C clock |
| EEPROM SDA | P0.3 | I²C data |
| LCD RW | P0.4 | Output |
| LCD RS | P0.5 | Output |
| LCD EN | P0.6 | Output |
| SW2 SOS | P0.7 | EINT2 input |
| SW1 menu | P0.9 | EINT3 input |
| LCD D0–D7 | P0.16–P0.23 | 8-bit data output |
| Keypad rows R0–R3 | P1.16–P1.19 | Output |
| Keypad columns C0–C3 | P1.20–P1.23 | Input |

## Circuit Connections

### GSM modem

| LPC2148 | A7670C |
|---|---|
| P0.0 / TXD0 | RXD |
| P0.1 / RXD0 | TXD |
| GND | GND — common ground is required |
| Separate regulated supply | Modem power input; size for transmit/call current peaks |
| SIM and antenna | Install as required by the module |

Check the exact A7670C carrier-board voltage and UART-level requirements before connecting it. Do not power the modem from an unsuitable LPC2148 board pin.

### EEPROM and switches

| Connection | Destination |
|---|---|
| P0.2 / P0.3 | EEPROM SCL / SDA |
| SDA and SCL | Appropriate pull-ups to the I²C logic supply |
| EEPROM A0, A1, A2 | GND for address `0x50` |
| EEPROM WP | GND when firmware writes are required |
| P0.7 | SW2 connected to GND |
| P0.9 | SW1 connected to GND |

### LCD and keypad

| LPC2148 | Destination |
|---|---|
| P0.16–P0.23 | LCD D0–D7 |
| P0.5 / P0.4 / P0.6 | LCD RS / RW / EN |
| P1.16–P1.19 | Keypad rows 0–3 |
| P1.20–P1.23 | Keypad columns 0–3 |

## Getting Started

### 1. Clone the repository

```bash
git clone https://github.com/Sarma-Doranala/Intelligent-Women-s-Safety-System-with-SOS-Network-Based-Location-Alerts-and-Remote-Cancellation.git
```

### 2. Build the firmware

1. Open `GSM project.uvproj` in Keil µVision, if included in the checked-out project.
2. Confirm the target device and peripheral configuration for the LPC2148.
3. Ensure all required source and header files are included in the project.
4. Enable **Create HEX File** in the target output settings.
5. Build the project and resolve any compiler or linker errors.

### 3. Flash the controller

1. Put the LPC2148 board into ISP mode.
2. Connect the programming serial interface.
3. Use Flash Magic to program the generated HEX file.
4. Reset the board and observe the LCD start-up messages.

### 4. Configure before testing

- Replace the factory default primary contact number with the intended number using the protected menu.
- Configure the secondary number, if used.
- Set and verify the RTC.
- Review the message interval and administrator PIN in the source before deployment or demonstration.
- Confirm the modem has a working SIM, antenna, adequate power and network registration.

### 5. First-use sequence

| Step | Action | Expected indication |
|---|---|---|
| 1 | Power the modem and allow it to boot; then power the controller | GSM initialization and readiness messages |
| 2 | Wait for EEPROM check | EEPROM status is displayed |
| 3 | Press SW1 and enter the configured PIN; press `#` to confirm | Access granted and main menu |
| 4 | Open NUMBER and configure PRIMARY and SECONDARY | Updated confirmation after storage verification |
| 5 | Open RTC and set time, day and date | LCD clock reflects the configured time |
| 6 | Hold SW2 for about 1.5 seconds | SOS session starts |
| 7 | Verify the contact receives the alert | SMS includes session information and location status/link |
| 8 | Reply with `STOP <code>` from a saved contact | SOS stops and confirmation is sent |

## Firmware Architecture

| Module | Files | Responsibility |
|---|---|---|
| Main application | `project_file.c` | Initialization, main loop, SOS trigger handling |
| External interrupts | `eint.c`, `eint.h` | EINT2 and EINT3 event flags |
| SOS session | `sos.c`, `sos.h` | Session lifecycle, alerts, updates and cancellation |
| GSM modem | `gsm.c`, `gsm.h` | AT commands, SMS, calls, network and location operations |
| UART | `uart.c`, `uart.h`, `uart_defines.h` | UART0 transmit/receive and receive buffering |
| Menu | `menu.c`, `menu.h` | PIN validation and configuration navigation |
| Contact management | `number_menu.c`, `number_menu.h` | Primary/secondary number entry and viewing |
| Settings | `settings.c`, `settings.h` | EEPROM defaults and message interval |
| RTC | `rtc.c`, `rtc.h`, `rtc_menu.c`, `rtc_menu.h` | Time, day and date functions |
| I²C / EEPROM | `i2c.c`, `i2c_eeprom.c`, `eeprom.c` and headers | I²C transactions and EEPROM access |
| Keypad / LCD | `kpm.c`, `lcd.c` and headers | Key scanning and display driver |
| Common support | `delay.c`, `defines.h`, `types.h` | Delay routines, definitions and data types |

The interrupt handlers should remain short: they set event flags, while the main application handles longer operations. The documented VIC arrangement is EINT2 in slot 0, EINT3 in slot 1 and UART0 receive in slot 2.

## Operating Workflow

### Start-up

```mermaid
flowchart TD
    A[Power on] --> B[Initialize LCD, keypad, I2C, RTC, UART and interrupts]
    B --> C[Initialize EEPROM settings]
    C --> D[Initialize and check GSM modem]
    D --> E[Display system status and RTC clock]
    E --> F[Main application loop]
    F --> G{SOS event?}
    G -- Yes --> H[Validate SW2 hold]
    H --> I[Start SOS session]
    G -- No --> J{Menu event?}
    J -- Yes --> K[PIN validation and menu]
    J -- No --> L[Run SOS task and refresh display]
    I --> L
    K --> L
    L --> F
```

### SOS session

1. SW2 generates the SOS interrupt event.
2. The main application debounces the input and checks the hold duration.
3. If the hold is long enough, the firmware reads the configured contacts.
4. A session code is generated and the SOS session becomes active.
5. The modem checks network availability and requests a network-based location.
6. The firmware sends the initial SMS and places the configured call sequence.
7. While active, the SOS task processes incoming commands and sends updates when the configured interval elapses.

### Stopping an SOS

- **Remote:** a message from a saved contact containing the correct `STOP <code>` command stops the session.
- **Local:** hold SW2 for approximately 5 seconds, then enter the administrator PIN.
- **Status request:** a saved contact can send `STATUS <code>` to request the current session information.

## Menu and Keypad

The keypad is a 4×4 matrix:

| | Column 0 | Column 1 | Column 2 | Column 3 |
|---|---:|---:|---:|---:|
| Row 0 | 1 | 2 | 3 | / |
| Row 1 | 4 | 5 | 6 | * |
| Row 2 | 7 | 8 | 9 | - |
| Row 3 | C | 0 | # | + |

- `#` confirms an entry when the required digits have been entered.
- `*` deletes the last entered digit.
- The documented PIN flow allows three failed attempts followed by a 30-second lockout.

| Menu | Options |
|---|---|
| Main menu | NUMBER, RTC, MSG GAP, EXIT |
| NUMBER | PRIMARY, SECONDARY, VIEW, RETURN |
| RTC | TIME, DAY, DATE, EXIT |
| MSG GAP | CHANGE, VIEW, RETURN |

The configuration menu is blocked while an SOS session is active.

## SMS Commands and Modem Operation

### Contact commands

| Incoming SMS | Expected behavior |
|---|---|
| `STOP <code>` | Stops the active SOS when sender and session code are valid |
| `STATUS <code>` | Returns session status and latest available location information |
| Incorrect code or unknown sender | Command is rejected; SOS remains active |

The session code shown in the alert must be used in the command. Do not publish real contact numbers or active session codes in screenshots or documentation.

### Example alert format

```text
SOS ALERT! HELP NEEDED.
ID:<session-code>
TIME:<time> <date>
LOC:<map-link-or-LOCATION-UNAVAILABLE>
REPLY STOP <session-code> TO STOP.
```

### AT-command operations

| Operation | Example command |
|---|---|
| Check modem response | `AT` |
| Disable command echo | `ATE0` |
| Set SMS text mode | `AT+CMGF=1` |
| Configure new-message indications | `AT+CNMI=2,1,0,0,0` |
| Check network registration | `AT+CEREG?` / `AT+CREG?` |
| Request network location | `AT+CLBS=1` |
| Send SMS | `AT+CMGS="<destination>"` followed by message and Ctrl-Z |
| Place a call | `ATD<destination>;` |
| End a call | `ATH` |

The firmware expects the modem's location response to be parsed according to the module firmware's response format. Verify this against the actual A7670C module before relying on the map link.

## EEPROM Storage

The project uses an AT24C256 I²C EEPROM at address `0x50`. The README's documented storage layout is:

| Address | Size | Contents |
|---|---:|---|
| `0x0000` | 11 bytes | Primary number (10 digits and terminator) |
| `0x0010` | 11 bytes | Secondary number |
| `0x0020` | 4 bytes | Settings marker, message interval and checksum |
| `0x7FF0` | 1 byte | Spare byte used by start-up write test |

The number-save flow reads the stored value back and verifies it before showing the update confirmation. Check the firmware's current EEPROM definitions before changing addresses or record formats.

### Settings defaults

The current `settings.h` defines:

| Setting | Value |
|---|---:|
| Minimum update interval | 30 seconds |
| Maximum update interval | 600 seconds |
| Default update interval | 45 seconds |
| Factory primary-number placeholder | `9*********` |

The primary-number placeholder is masked in the source. Configure a real contact number through the device menu rather than committing personal phone numbers to the repository.

## Test Checklist

Record the actual hardware result for each test before describing it as passed.

| ID | Test | Expected result |
|---|---|---|
| T01 | Open SW1 menu in standby | PIN prompt appears |
| T02 | Change RTC | LCD displays configured time/date |
| T03 | Save primary number and power-cycle | Number is retained in EEPROM |
| T04 | Short tap on SW2 | No SOS starts |
| T05 | Hold SW2 for required duration | SOS starts and initial SMS is attempted |
| T06 | Wait for configured interval | Update SMS is attempted |
| T07 | Send valid `STOP <code>` from a saved contact | SOS stops and confirmation is sent |
| T08 | Send command from unknown number or with wrong code | Command is rejected |
| T09 | Send valid `STATUS <code>` | Status response is returned |
| T10 | Test unavailable network location | Clear unavailable/last-known status is reported |
| T11 | Test with no network | Failure/retry status is handled |
| T12 | Press SW1 during active SOS | Configuration menu remains blocked |
| T13 | Perform local cancel with valid PIN | SOS stops and cancellation is reported |

## Troubleshooting

| Symptom | Checks |
|---|---|
| GSM not found | Cross TX/RX correctly, common ground, modem supply, boot time and PWRKEY if required |
| No network | SIM activation, antenna connection, signal and network availability |
| SMS/call failure | SIM service, balance, network registration and modem response |
| Location unavailable | Test `AT+CLBS=1`, check network registration and verify the response format |
| EEPROM not found | SDA/SCL wiring, pull-ups, power and A0–A2 address pins |
| EEPROM write failure | Check WP is low and verify I²C wiring and supply |
| SOS does not start | Hold SW2 for the full configured duration and verify a contact number is saved |
| Modem resets during call | Use a separate supply capable of handling current peaks |
| LCD is blank | Check LCD power, contrast potentiometer and data/control wiring |

## Output Photos

The `Output_Photos/` directory is reserved for actual hardware and LCD output photographs. Keep the original firmware files in the repository root unchanged.

| Folder | Suggested contents |
|---|---|
| `Output_Photos/System_Initialization/` | Power-on, GSM initialization and EEPROM status |
| `Output_Photos/LCD_Menu/` | Main menu, PIN entry and keypad screens |
| `Output_Photos/RTC_Display/` | Time, day and date screens |
| `Output_Photos/SOS_Alerts/` | SOS status, SMS alert and remote cancellation confirmation |

When the photographs are uploaded, embed them here using relative Markdown paths, for example:

```markdown
![System initialization](Output_Photos/System_Initialization/initialization.jpg)
```

## Project Structure

The source code is organized by file type. Each module remains a separate file so the firmware stays modular and easy to maintain.

```text
.
├── C_Files/
│   ├── project_file.c
│   ├── gsm.c
│   ├── sos.c
│   ├── uart.c
│   ├── eint.c
│   ├── i2c.c
│   ├── i2c_eeprom.c
│   ├── eeprom.c
│   ├── lcd.c
│   ├── kpm.c
│   ├── menu.c
│   ├── number_menu.c
│   ├── rtc.c
│   ├── rtc_menu.c
│   ├── settings.c
│   ├── delay.c
│   └── display_memu.c
├── Header_Files/
│   ├── defines.h
│   ├── types.h
│   ├── gsm.h
│   ├── sos.h
│   ├── uart.h
│   ├── uart_defines.h
│   ├── eint.h
│   ├── i2c.h
│   ├── i2c_defines.h
│   ├── i2c_eeprom.h
│   ├── eeprom.h
│   ├── lcd.h
│   ├── kpm.h
│   ├── menu.h
│   ├── number_menu.h
│   ├── rtc.h
│   ├── rtc_menu.h
│   ├── settings.h
│   ├── delay.h
│   └── display_memu.h
├── Output_Photos/
├── GSM project.uvproj
├── Startup.s
└── README.md
```

**Keil project note:** The project file has been updated to point to source files inside `C_Files/` and to add `Header_Files/` to the C include search path. Open the updated `GSM project.uvproj` after cloning.

## Technical Specifications

| Parameter | Documented configuration |
|---|---|
| Microcontroller | LPC2148 (ARM7TDMI-S) |
| Crystal | 12 MHz |
| Core / peripheral clock | 60 MHz / 15 MHz |
| UART | UART0, 8N1; firmware documentation describes 115200 baud with 9600 fallback |
| I²C | 100 kHz; AT24C256 at `0x50` |
| External interrupts | EINT2 (SW2) and EINT3 (SW1) |
| UART receive | Interrupt-driven |
| SOS trigger hold | Approximately 1.5 seconds |
| Local cancellation hold | Approximately 5 seconds plus PIN |
| Message interval | 30–600 seconds; default 45 seconds |
| Session code | 6 digits |

## Limitations and Future Work

### Known limitations

- Cellular-network location is approximate and may be unavailable or stale.
- Modem response formats and AT-command behavior must be verified against the exact module firmware.
- Modem acceptance of an SMS does not prove delivery or that a recipient read it.
- Blocking modem operations can temporarily delay keypad handling and incoming-command processing.
- The administrator PIN and timer/RTC-derived session code are prototype-level mechanisms, not strong security.
- An active SOS session may be lost after reset or power interruption if it is not persisted.
- RTC backup power is needed to retain time through a power failure.
- Network coverage, antenna placement, SIM service and SMS charges affect operation.

### Future enhancements

- GNSS-based positioning where supported by the modem variant
- Persistent SOS event logging and recovery after reset
- CRC-protected, redundant EEPROM records
- Secure PIN provisioning and stronger session-code generation
- Non-blocking modem state machine
- Buzzer, LED and battery-status feedback
- Wearable enclosure, waterproofing and field testing
- Acknowledgement-based escalation and monitoring dashboard

## Author

**Sarma Doranala**  
GitHub: [@Sarma-Doranala](https://github.com/Sarma-Doranala)

---

*This repository documents an educational prototype. Validate hardware wiring, power requirements, firmware behavior and network performance on the actual board before any demonstration.*
