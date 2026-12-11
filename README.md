# 🌊 Underwater ROV for Marine Robotics

![Status](https://img.shields.io/badge/status-completed-success)
![Paper](https://img.shields.io/badge/Published-IJIRT%20Vol.12%20Issue%2011-red)
![Design](https://img.shields.io/badge/Registered%20Design-No.%20496211--001-blue)
![ESP32-S3](https://img.shields.io/badge/ESP32--S3-controller-E7352C?logo=espressif&logoColor=white)

**Design and Development of a 3D-Printed Educational Underwater ROV for Marine Robotics Learning**

A low-cost, modular underwater **Remotely Operated Vehicle (ROV)** with 3D-printed parts. It's controlled from a web dashboard over Wi-Fi, streams live video from an ESP32-CAM, and monitors pressure, temperature, humidity and obstacle distance in real time.

Built as the **Semester 1 Marine Robotics project** of the B.Tech in AI & Robotics, Atlas SkillTech University, Mumbai (Sep – Dec 2025).

<p align="center">
  <img src="docs/images/rov_cad_render.jpg" width="45%" alt="CAD model" />
  <img src="docs/images/rov_prototype_build.jpg" width="38%" alt="Fabricated prototype" />
</p>
<p align="center"><i>Left: CAD model · Right: fabricated prototype with electronics</i></p>

---

## 🏅 Recognition

### 📄 Published research paper
> S. Sawant, D. Sawant, R. Mhatre, D. Gohil, R. Henry, *"Design and Development of a 3D-Printed Educational Underwater ROV for Marine Robotics Learning,"* **International Journal of Innovative Research in Technology (IJIRT)**, Vol. 12, Issue 11, pp. 12964–12966, April 2026. ISSN 2349-6002. Paper ID 199168.

📥 [Read the paper on IJIRT (PDF)](https://ijirt.org/publishedpaper/IJIRT199168_PAPER.pdf)

### 🏛️ Registered industrial design (Govt. of India)
| Field | Detail |
|---|---|
| Title | *Structure for Underwater ROV for Marine Robotics* |
| Design number | **496211-001** · Class 12-06 |
| Registered | 26 March 2026 (certificate issued 27 May 2026) |
| Office | The Patent Office, Government of India |

---

## 📐 Specifications

| Parameter | Value |
|---|---|
| Dimensions | 50 cm × 30 cm × 20 cm |
| Weight | ~7.2 kg |
| Chassis | Modular cuboid of hollow PVC tubes with elbow joints; acrylic-stabilised base |
| Printed parts | Base, enclosures and propellers (PLA / PETG) |
| Thrusters | 4 × 12 V DC motors with 3D-printed propellers (2 forward/back, 2 left/right) |
| Motion | 2-DOF planar movement |
| Controller | ESP32-S3 |
| Camera | ESP32-CAM live stream |
| Sensors | BMP280 (pressure + temperature), DHT11 (humidity), HC-SR04 ultrasonic (obstacles) |
| Drivers | 2 × L298N |
| Power | 12 V battery |
| Lighting | LED strip on the chassis |

## 🧊 3D CAD model

📦 [`cad/rov_base_and_enclosures.stl`](cad/rov_base_and_enclosures.stl): open it on GitHub to rotate and zoom the model in the built-in 3D viewer.

The model contains the **3D-printed parts**: the base platform, the side and rear motor enclosures, and the propellers (about 35 × 33 × 10 cm). The outer cuboid **frame was built from hollow PVC pipes and elbow joints**, so it isn't part of the CAD file.

## 🔧 System architecture

```mermaid
flowchart LR
    S["Sensors<br/>BMP280 · DHT11 · HC-SR04"] --> M["ESP32-S3<br/>(master)"]
    W["Web controller<br/>(Wi-Fi dashboard)"] <--> M
    C["ESP32-CAM<br/>live stream"] --> W
    B["12 V battery"] --> D["2 × L298N<br/>motor drivers"]
    M --> D --> T["4 × thrusters"]
```

- The **ESP32-S3** hosts a Wi-Fi web controller, reads the sensors and drives the thrusters through two L298N drivers.
- The **ESP32-CAM** streams live underwater video.
- Motor-driver enclosures on the sides and back are sealed with screwed plates to keep them airtight.

## 🖥️ Web control dashboard

The ESP32-S3 serves a dark-themed dashboard straight from its own memory, with live sensor graphs and Forward / Left / Right / Stop controls, and a speed slider, so the ROV can be driven from any phone or laptop on the same Wi-Fi.

## 📊 Hydrodynamic model and control

**Thrust** from each propeller grows with the square of its rotational speed:

$$F = k\,\omega^2$$

**Drag** opposes the motion:

$$F_d = \tfrac{1}{2}\,\rho\,C_d\,A\,v^2$$

**PID control** (for example, depth hold with error = desired depth − actual depth):

$$u(t) = K_p e(t) + K_i \int_0^t e(\tau)\,d\tau + K_d \frac{de(t)}{dt}$$

## 📁 Repository structure
```
underwater-rov-marine-robotics/
├── firmware/rov_esp32s3/rov_esp32s3.ino   # web controller, sensors, thrusters
├── cad/rov_base_and_enclosures.stl         # 3D-printed parts (PVC pipe frame not included)
├── docs/images/                           # CAD render and prototype photos
└── README.md
```

## 🚀 Running the firmware
1. Install the Arduino ESP32 core and these libraries: **Adafruit BMP280**, **DHT sensor library**.
2. Set your Wi-Fi name and password at the top of `rov_esp32s3.ino` (or keep the built-in access point mode).
3. Flash it to the ESP32-S3, open the IP address shown on the Serial Monitor, and drive the ROV from the dashboard.

## 🔮 Future work
- Brushless (BLDC) thrusters for more thrust and reliability
- IMU-based closed-loop stabilisation and depth hold
- 6-DOF redesign with pitch and roll thrusters
- ML-based autonomous navigation and underwater mapping

## 👥 Team
Shreeya Sawant · Daksh Sawant · **Ritika Mhatre** · Daksh Gohil
Mentor: **Prof. Dr. Rabinder Henry**, Department of AI & Robotics, Atlas SkillTech University
