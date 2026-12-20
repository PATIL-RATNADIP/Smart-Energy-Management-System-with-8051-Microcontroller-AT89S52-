# Smart Energy Management System with 8051 Microcontroller (AT89S52)

![Platform](https://img.shields.io/badge/Platform-AT89S52%20\(8051\)-E7352C) ![Communication](https://img.shields.io/badge/Communication-SIM900A%20GSM%2FGPRS-blue) ![ADC](https://img.shields.io/badge/ADC-ADC0804%20%2B%20CD4051BE-orange) ![Display](https://img.shields.io/badge/Display-16x2%20LCD-green) ![Course](https://img.shields.io/badge/Course-MICA%20\(ELPCC404\)-blueviolet)

**Course Project Report – Microcontroller & Integrated Circuit Based Application (ELPCC404 – Sem IV)**\
*Course In-Charge: Mr. Sachin V. Shelar*\
*AISSMS Institute of Information Technology, Pune*

---

## 📌 Overview

This project implements a cost-effective, reliable, and user-friendly smart energy auditing and load management system using the **AT89S52 (8051)** microcontroller. The system continuously measures real-time voltage and current using a **ZMPT101B** voltage sensor and **ACS712** current sensor multiplexed through a **CD4051BE** analog multiplexer into an **ADC0804** converter. It calculates power consumption and estimated electricity cost, displays live parameters on a **16×2 LCD**, enables remote monitoring and control via a **SIM900A GSM/GPRS** module, and automatically disconnects loads using a relay when power exceeds a predefined safety limit.

---

## ✨ Features

* **Real-Time Parameter Measurement:** Alternately senses AC voltage (`ZMPT101B`) and current (`ACS712`) using a `CD4051BE` analog multiplexer and `ADC0804`.
* **Power & Cost Estimation:** Calculates instantaneous power ($P = V \times I$), cumulative energy units (kWh), and estimated electricity cost based on a user-defined tariff.
* **Local LCD Feedback:** Displays real-time voltage, current, power, and cost on a `16×2` alphanumeric LCD.
* **Remote Monitoring & Control:** Sends telemetry data to a web interface and receives ON/OFF load commands through the `SIM900A` GSM/GPRS module.
* **Automatic Overload Protection:** Continuously compares load power against a predefined limit and trips the relay to disconnect unnecessary loads during an overload condition.

---

## 🛠️ Hardware Requirements

| Sr. No. | Component | Quantity | Function |
| :--- | :--- | :---: | :--- |
| 1 | AT89S52 (8051) Microcontroller / UDB Kit | 1 | Main processing and control unit |
| 2 | Voltage Sensor (ZMPT101B) | 1 | Measures AC load voltage |
| 3 | Current Sensor (ACS712) | 1 | Measures AC/DC load current |
| 4 | Analog Multiplexer (CD4051BE) | 1 | Switches between voltage and current sensor signals |
| 5 | ADC0804 | 1 | 8-bit Analog-to-Digital Converter |
| 6 | 16×2 LCD Display | 1 | Local real-time parameter display |
| 7 | GSM/GPRS Module (SIM900A) | 1 | Remote web interface communication & SMS/load control |
| 8 | Relay Module (5V) | 1 | Connects/disconnects the electrical load |
| 9 | 5V Regulated Power Supply | 1 | Powers the microcontroller, sensors, and modules |
| 10 | Jumper Wires & Connecting Cables | As required | Circuit connections |

---

## 🔌 Circuit Connections

| Component Pin | AT89S52 Pin / Connection |
| :--- | :--- |
| **ADC0804** `DB0` – `DB7` | `P1.0` – `P1.7` |
| **ADC0804** `WR` | `P3.6` (`*WR`) |
| **ADC0804** `RD` | `P3.7` (`*RD`) |
| **ADC0804** `INTR` | `P3.2` (`*INT0`) |
| **ADC0804** `CLK IN` | `P0.2` (`AD2`) |
| **ADC0804** `VIN(+)` | `CD4051BE` `OUT/IN` |
| **CD4051BE** `A` | `P3.3` (`*INT1`) |
| **CD4051BE** `B` | `P3.4` (`T0`) |
| **CD4051BE** `I/O 0` | `ZMPT101B` `OUT` |
| **CD4051BE** `I/O 1` | `ACS712` `O/P` |
| **16×2 LCD** `RS` | `P2.0` (`A8`) |
| **16×2 LCD** `E` | `P2.1` (`A9`) |
| **16×2 LCD** `D4` – `D7` | `P2.4` – `P2.7` |
| **SIM900A** `GSM_TX` | `P3.0` (`RXD`) |
| **SIM900A** `GSM_RX` | `P3.1` (`TXD`) |
| **Relay Module** `IN` | `P2.5` (`A13`) |
| **VCC / GND (All Modules)** | Regulated `+5V` and Common `GND` |

> **Important:** Ensure all components (AT89S52, ADC0804, CD4051BE, sensors, LCD, SIM900A, and Relay Module) share a **common ground**. Handle AC mains connections to the ZMPT101B, ACS712, and Relay with proper insulation and safety precautions.

---

## 💻 Software Requirements

* **Keil µVision 5** (C51 Toolchain for compiling Embedded C code to `.hex`)
* **PROGISP** (with USBasp programmer for flashing the AT89S52)
* **Required Libraries / Headers:**
  * `reg52.h` (built-in AT89S52 SFR definitions)
  * `stdio.h` / `string.h` (for string formatting and AT command handling)

---

## ⚙️ Working Principle

1. On startup, the **AT89S52** initializes the **16×2 LCD**, **UART serial communication** (for the SIM900A GSM module), and I/O ports.
2. Since the **ADC0804** has only one analog input, the microcontroller controls the **CD4051BE multiplexer** select lines (`A`, `B`) to switch between sensors:
   * `00`: Selects the **ZMPT101B** voltage sensor.
   * `01`: Selects the **ACS712** current sensor.
3. The selected analog signal is converted into an 8-bit digital value by the **ADC0804** and read through Port 1 (`P1.0`–`P1.7`).
4. The microcontroller calculates voltage ($V$), current ($I$), power ($P = V \times I$), energy consumed, and estimated cost, then updates the **16×2 LCD** in real time:

   ```text
   V:230V  I:1.2A
   P:276W  C:Rs 2.2
   ```
5. Simultaneously, the AT89S52 sends the calculated data to a web page via the **SIM900A** module over GPRS.
6. If the measured power exceeds the predefined limit ($P > P_{\text{limit}}$), the microcontroller triggers the **Relay** to disconnect unnecessary loads for protection. Otherwise, it responds to ON/OFF control commands received from the web interface.

---

## 📂 Suggested Repository Structure

```text
at89s52-smart-energy-management/
├── src/
│   └── SEM_8051.c                     # Main AT89S52 Embedded C source code
├── docs/
│   ├── block_diagram.png          # System block diagram
│   ├── schematic.jpg              # Circuit schematic (8051.EMS.drawio.jpg)
│   └── flowchart.png              # System flowchart
└── README.md
```

---

## 🚀 How to Run

1. Open **Keil µVision 5** and create a new project targeting **Atmel → AT89S52**.
2. Add `src/main.c` to **Source Group 1**.
3. Go to **Options for Target → Output** and check **Create HEX File**.
4. Build the project (`F7`) to generate the `.hex` file.
5. Connect the **USBasp** programmer to the AT89S52 development board and open **PROGISP**.
6. Select **AT89S52**, load the generated `.hex` file, and click **Auto** to flash the microcontroller.
7. Power up the system and monitor live readings on the 16×2 LCD and web interface.

---

## 🔮 Future Scope

* High-resolution multi-channel ADC integration for improved measurement accuracy and true RMS calculation.
* Accurate power factor monitoring and reactive power analysis.
* Non-volatile memory (EEPROM) integration to retain cumulative energy units and tariff settings after power loss.
* Cloud dashboard enhancements with historical usage graphs and automated SMS/email overload alerts.

---

## 📄 License

This project is open-source and intended for educational and academic use.