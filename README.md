# <img width="1774" height="887" alt="image" src="https://github.com/user-attachments/assets/336f7fa4-9247-4633-b55e-f09633c0fbaa" /> QuakeLocate 

### 📡 Stay connected when everything else goes offline.

QuakeLocate is a student-built earthquake communication prototype developed for the Interdisciplinary Design Project course.

The project uses **ESP32** and **LoRa** devices to exchange emergency messages when mobile networks, internet access, or electricity are unavailable.

> ⚠️ QuakeLocate is an educational prototype. It is not a certified earthquake detector or life-safety device.

---

## 🎯 What Problem Are We Solving?

After an earthquake, mobile networks and internet services may stop working. People inside a building may not be able to report their location or status.

QuakeLocate aims to create a small local communication network that can:

- 📡 Send messages without internet access
- 🏢 Identify the floor or location of a node
- 📟 Display warnings on a pager
- 💡 Turn on an earthquake warning LED
- 📳 Activate a vibration motor
- 📊 Transfer device information to an MQTT dashboard
- 🔋 Continue operating with battery power

A received message only shows that a device sent information. It does not prove that a person is alive, safe, or uninjured.

---

## 🧩 System Components

### 📟 Pager

The pager receives LoRa messages and informs the user.

It contains:

- ESP32
- Ra-02 LoRa module
- LCD1602 screen
- Vibration motor
- BC337 transistor
- 1N5819 protection diode
- Warning LED
- Three control buttons

When the pager receives a message containing `DEPREM`:

```text
NODE1 DEPREM
```

it:

1. 📺 Displays the message on the LCD
2. 💡 Turns on the warning LED
3. 📳 Activates the vibration motor
4. ✅ Waits for the user to confirm the warning

---

### 📍 Node

The node represents a predefined point inside the building.

Its responsibilities are:

- Sending its node identity
- Reporting status information
- Sending emergency messages
- Communicating without internet access

Example node message:

```text
NODE1 DEPREM
```

The node firmware belongs in:

```text
firmware/node/node.ino
```

---

### 📡 Access Point

The access point coordinates communication between devices.

Its responsibilities are:

- Receiving messages from nodes
- Tracking node status
- Forwarding warnings to the pager
- Sending data to the MQTT dashboard

The access point firmware belongs in:

```text
firmware/access_point/access_point.ino
```

---

### 📊 MQTT Dashboard

The dashboard displays node and system information.

The current dashboard uses representative test values. Direct communication between the physical access point and the MQTT dashboard will be completed during system integration.

Dashboard files belong in:

```text
dashboard/
```

---

## 🗺️ How Does It Work?

```mermaid
flowchart LR
    N["📍 Node"] -->|LoRa| A["📡 Access Point"]
    A -->|LoRa| P["📟 Pager"]
    A -->|MQTT| D["📊 Dashboard"]
```

During direct communication tests:

```mermaid
flowchart LR
    N["📍 Node"] -->|NODE1 DEPREM| P["📟 Pager"]
    P --> L["💡 LED"]
    P --> M["📳 Motor"]
    P --> S["📺 LCD"]
```

---

## ✅ What Have We Tested?

- ✅ Node-to-pager LoRa communication
- ✅ Access-point-to-pager LoRa communication
- ✅ Automatic LoRa message transmission
- ✅ Pager LCD message display
- ✅ Vibration-motor notification
- ✅ Warning-LED notification
- ✅ Pager confirmation button
- 🚧 Physical MQTT integration
- 🚧 Battery-duration testing
- 🚧 Final device enclosures

---

## 🗂️ Repository Structure

```text
QuakeLocate/
├── 📄 README.md
│
├── firmware/
│   ├── pager/
│   │   └── pager.ino
│   ├── node/
│   │   └── node.ino
│   └── access_point/
│       └── access_point.ino
│
├── dashboard/
│   └── README.md
│
├── hardware/
│   ├── pin_connections.md
│   ├── power_connections.md
│   ├── bill_of_materials.md
│   └── diagrams/
│
├── docs/
│   ├── system_architecture.md
│   ├── user_manual.md
│   ├── test_plan.md
│   ├── safety_notes.md
│   └── photos/
│
└── tests/
    ├── test_results.md
    └── results/
```

---

## 🔧 Main Hardware

| Component | Purpose |
|---|---|
| ESP32 | Main controller |
| Ra-02 SX1278 | 433 MHz LoRa communication |
| LCD1602 | Displays received messages |
| Vibration motor | Silent warning |
| LED | Visual earthquake warning |
| BC337 | Controls the vibration motor |
| 1N5819 | Protects the transistor from motor voltage |
| Push buttons | Message navigation and confirmation |
| TP4056 | Battery charging and protection |
| Boost converter | Provides the required supply voltage |
| HC-SR04 | Experimental node-position monitoring |

---

## 📻 LoRa Settings

All communicating devices must use the same settings:

```text
Frequency       : 433 MHz
Spreading factor: 7
Bandwidth       : 125 kHz
Coding rate     : 4/5
CRC             : Enabled
```

> 📌 Always connect the antenna before transmitting.

---

## 💻 Arduino Libraries

Install the following libraries in Arduino IDE:

- `LoRa by Sandeep Mistry`
- `LiquidCrystal`
- `SPI`

---

## 🚀 Running the Firmware

1. Open the required `.ino` file in Arduino IDE.
2. Select the correct ESP32 board.
3. Select the correct serial port.
4. Connect the LoRa antenna.
5. Upload the firmware.
6. Open Serial Monitor at `115200` baud.
7. Watch the messages fly! 🚀

---

## 🔌 Important Safety Notes

- ⚡ Ra-02 must be powered with **3.3 V**, not 5 V.
- 📡 Never transmit without a LoRa antenna.
- 🌍 All GND connections must be common.
- 📳 Never connect the vibration motor directly to an ESP32 GPIO.
- 🔁 Use a flyback diode across the vibration motor.
- 📏 HC-SR04 ECHO requires a voltage divider.
- 🔋 Use a protected charging module for rechargeable batteries.
- 🔥 Do not charge prototype batteries unattended.

---

## 📸 Project Evidence

Photos and screenshots will be stored under:

```text
docs/photos/
```

Planned evidence:

- 📟 Completed pager
- 📍 Completed node
- 📡 Completed access point
- 🔌 Internal circuit connections
- 📊 MQTT dashboard screenshot
- 📶 Node-to-pager communication test
- 📶 Access-point-to-pager communication test
- 🧪 Testing setup and results

---

## 📊 Current Status

| Part | Status |
|---|---|
| Pager hardware | ✅ Completed |
| Pager firmware | ✅ Completed |
| Node-to-pager communication | ✅ Tested |
| Access-point-to-pager communication | ✅ Tested |
| Node firmware in repository | ⏳ To be added |
| Access point firmware | 🔍 To be confirmed |
| MQTT dashboard | 🧪 Representative values |
| Physical MQTT integration | 🚧 In progress |
| Battery integration | 🚧 In progress |
| Final enclosures | 🚧 In progress |

---

## 👩‍💻 Team 2

QuakeLocate was developed by Team 2 at İstanbul Atlas University.

- 👩‍💻 Yasemin Eroğlu
- 👩‍💻 Zeynep Ece Tuzla
- 👩‍💻 İpekgül Yeşim
- 👩‍💻 Şeyma Yılmaz
- 👩‍💻 Şevval İpek Topçu
---

## 🌟 Our Goal

Our goal is simple:

> Even when the internet goes silent, the devices should still be able to say:  
> **“I am here.”** 📍📡
