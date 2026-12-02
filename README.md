# SafeSphere
IoT-based safety system for early detection of harmful gases and fire hazards, featuring real-time alerts.

**SafeSphere** is an IoT-powered safety system designed to detect potential indoor hazards, including gas leaks, smoke, poor air quality and fire incidents, and provide timely warnings through local alarms and remote notifications.

The project combines embedded systems, environmental sensing and wireless communication to improve awareness of potentially dangerous conditions in residential, educational and commercial environments.

---

## 🚨 The Problem

Indoor hazards such as gas leaks, smoke accumulation and fire outbreaks can develop without immediate awareness. Delayed detection and response can result in toxic exposure, injuries, loss of life and significant property damage.

SafeSphere explores how affordable embedded technology and IoT connectivity can help improve early hazard awareness.

## 💡 The Solution

SafeSphere continuously monitors its surrounding environment using multiple sensing modules. When configured hazard conditions are detected, the system activates local warning mechanisms and can send remote notifications through Telegram when an internet connection is available.

## ✨ Key Features

- **Gas and Smoke Detection:** Uses the MQ-2 sensor to detect changes associated with combustible gases and smoke.
- **Air Quality Monitoring:** Uses the MQ-135 sensor to monitor changes in air-quality-related sensor readings.
- **Flame Detection:** Uses a flame detection module to identify flame indications.
- **Local Alert System:** Activates a buzzer and warning LED when configured hazard thresholds are exceeded.
- **LCD Display:** Provides local system status and warning information.
- **Remote Notifications:** Sends Telegram alerts when an internet connection is available.
- **Wi-Fi Provisioning:** Allows users to configure Wi-Fi credentials through a local setup webpage.
- **Offline Local Operation:** Local detection and warning functions are designed to operate independently of internet connectivity.
- **Alert Silencing:** Allows the audible alarm to be silenced while visual warning indications remain active.

## ⚙️ System Architecture

SafeSphere follows a simple embedded IoT architecture:

1. **Sensing:** Sensors continuously collect environmental readings.
2. **Processing:** The ESP32 processes sensor readings and evaluates configured detection thresholds.
3. **Local Response:** The system activates the buzzer, LED and LCD warning indicators when a hazard condition is detected.
4. **Remote Communication:** When connected to Wi-Fi and the internet, the ESP32 sends notifications through Telegram.

## 🔩 Hardware Components

| Component | Function |
|---|---|
| ESP32 | Main processing and wireless communication |
| MQ-2 | Gas and smoke sensing |
| MQ-135 | Air-quality-related sensing |
| Flame Sensor | Flame indication detection |
| 16×2 I2C LCD | Local status display |
| Active Buzzer | Audible warning |
| Red LED | Visual warning |
| Push Button | Audible alarm silencing |
| BC547 Transistor | Buzzer switching driver |

## 💻 Technologies Used

- Embedded C/C++ 
- ESP32 Microcontroller
- Arduino IDE
- Internet of Things (IoT)
- Wi-Fi Communication
- Telegram Bot API
- LCD I2C Communication
- Environmental Sensor Integration

## 🏗️ Project Development

SafeSphere was developed through the integration of individual hardware modules into a unified embedded safety system.

Development involved:

- Sensor testing and baseline measurement.
- ESP32 hardware integration.
- Sensor threshold configuration.
- LCD and alert-system implementation.
- Wi-Fi access point provisioning.
- Remote notification integration.
- Hardware debugging and system testing.

## 🎯 Potential Applications

SafeSphere is designed around use cases in:

- Residential buildings.
- Student hostels and accommodation facilities.
- Schools and educational institutions.
- Offices and commercial buildings.
- Restaurants and indoor cooking environments.

## 🔮 Future Improvements

Planned development areas include:

- Sensor calibration and improved detection reliability.
- Advanced event classification and false-alarm reduction.
- Battery backup and power-failure monitoring.
- Improved enclosure and hardware integration.
- Historical sensor-data logging.
- Enhanced remote monitoring dashboard.
- Expanded testing across different indoor environments.

## ⚠️ Project Status & Safety Disclaimer

**Status: Prototype / Research and Development**

SafeSphere is an experimental engineering prototype. Its sensor readings and detection thresholds have not been certified as measurements of hazardous gas concentrations or as proof of safe air quality.

The system is not a certified fire alarm, gas detector or replacement for approved safety equipment. Further calibration, controlled testing, reliability assessment and applicable regulatory certification are necessary before real-world safety deployment.

## 👨‍💻 Project Focus

SafeSphere demonstrates practical applications of:

- Embedded Systems Engineering
- Internet of Things (IoT)
- Hardware–Software Integration
- Wireless Communication
- Environmental Monitoring
- Automated Alert Systems

---

**Building technology that helps people become aware of danger before it escalates.**

*SafeSphere — Detect Earlier. Alert Faster. Stay Aware.*
