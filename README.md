# STM32 NUCLEO-F767ZI IIoT Environment & Air Quality Monitoring Node

[![MCU](https://img.shields.io/badge/MCU-STM32%20NUCLEO--F767ZI%20(Cortex--M7)-03234B?style=flat-square&logo=stmicroelectronics)](#hardware-pinout)
[![Firmware](https://img.shields.io/badge/Firmware-STM32CubeIDE%20%2F%20HAL%20(Embedded%20C)-00599C?style=flat-square&logo=c)](firmware/README.md)
[![Cloud](https://img.shields.io/badge/Cloud-ESP8266%20%2B%20ThingSpeak%20HTTP-00B388?style=flat-square)](#cloud-telemetry--thingspeak-dashboard)
[![Internship](https://img.shields.io/badge/Internship-ERNET%20India%20(IIITDM%20Kancheepuram)-F59E0B?style=flat-square)](#author)

An Industrial IoT (IIoT) multi-sensor environmental monitoring and hazardous gas safety node built on the **STM32 NUCLEO-F767ZI** (`ARM Cortex-M7`) during my internship at **ERNET India (IIITDM Kancheepuram)**. It polls atmospheric pressure, temperature, humidity, air quality, and combustible gas sensors concurrently, updates a **`128×64` SSD1306 OLED** locally at `2 Hz`, enforces a **3-state safety alarm FSM (`<500 ms` response)**, and streams 5 telemetry fields to **ThingSpeak Cloud** via an **ESP-01 (ESP8266)** Wi-Fi module over `USART3`.

---

## Hardware Prototype & Live OLED Output

<p align="center">
  <img src="images/hardware_prototype.jpg" alt="STM32 NUCLEO-F767ZI Hardware Prototype Assembly" width="54%" />
  <img src="images/oled_readings.jpg" alt="SSD1306 OLED Live Sensor Output" width="42%" />
</p>

---

## Key Features & Validated Performance

- **Multi-Sensor Acquisition:** Interfaces **BMP180** (barometric pressure & ambient temp), **DHT11** (relative humidity & temp via `TIM6` `1 µs` timer ticks with `100 µs` timeout guards), **MQ135** (air quality), and **MQ2** (combustible gas & smoke via dynamic `ADC1` channel switching).
- **Local Operator HMI:** Displays 4 real-time diagnostic rows on a **`128×64` SSD1306 I2C OLED** at a flicker-free **`2 Hz`** refresh rate (`T`, `P`, `DHT T/H`, `MQ135 / MQ2` or active alert banners).
- **Deterministic 3-State Safety FSM (`<500 ms` latency):**
  - `ALARM_NORMAL` (Gas `≤ 1500` ADC): Red LED OFF, Buzzer OFF
  - `ALARM_ACTIVE` (Gas `> 1500` ADC): Red Warning LED (`PE13`) ON, Active Buzzer (`PF14`) ON, OLED shows `!! GAS ALERT !!`
  - `ALARM_MUTED` (Tactile Mute Pushbutton `PE11` pressed): Buzzer silenced immediately while Red LED and cloud updates remain active (`!! ALERT (MUTED) !`); auto-resets when gas drops below `1500`
- **Resilient Wi-Fi Cloud Telemetry:** Communicates with an **ESP-01 (ESP8266)** module over `USART3` (`115,200` baud) using a non-blocking `ESP_WaitFor()` scanner that clears Overrun (`ORE`) and Frame (`FE`) UART error flags, achieving **`100%` packet delivery** at `15 s` ThingSpeak update intervals.

---

## System Architecture & Firmware Flowchart

<p align="center">
  <img src="images/block_diagram.jpg" alt="STM32F767ZI IIoT System Block Diagram" width="50%" />
  <img src="images/flowchart.jpg" alt="Firmware and Alarm FSM Flowchart" width="46%" />
</p>

---

## Cloud Telemetry & ThingSpeak Dashboard

Streams 5 HTTP `GET` fields (`field1` BMP180 Temp, `field2` Pressure, `field3` DHT11 Humidity, `field4` MQ135, `field5` MQ2) every `15 s` over TCP port `80` to `api.thingspeak.com`:

<p align="center">
  <img src="images/thingspeak_fields_1_4.jpg" alt="ThingSpeak Fields 1 to 4 Telemetry Charts" width="54%" />
  <img src="images/thingspeak_mq2_chart.jpg" alt="ThingSpeak Field 5 MQ2 Smoke Spike Chart" width="42%" />
</p>

---

## Hardware Pinout (`STM32 NUCLEO-F767ZI`)

| MCU Pin | Header | Peripheral / Mode | Connected Device | Notes |
| :--- | :---: | :--- | :--- | :--- |
| `PB8` / `PB9` | `I2C1` | `I2C1_SCL` / `I2C1_SDA` (`100 kHz`) | BMP180 (`0x77`), SSD1306 (`0x3C`) | Shared sensor + OLED bus |
| `PE0` | `GPIO` | `GPIO` + `TIM6` (`1 µs` tick) | DHT11 Sensor | Single-wire timing with `100 µs` guards |
| `PA3` | `A0` | `ADC1_CHANNEL_3` (12-bit) | MQ135 Air Quality Sensor | Dynamic single-conversion polling |
| `PC0` | `A1` | `ADC1_CHANNEL_10` (12-bit) | MQ2 Gas & Smoke Sensor | Dynamic single-conversion polling |
| `PB10` / `PB11` | `USART3` | `USART3_TX` / `USART3_RX` (`115200`) | ESP-01 (ESP8266) Wi-Fi | ThingSpeak HTTP `GET` client |
| `PE13` | `D3` | `GPIO_Output` | Red Warning LED | Visual gas-breach indicator |
| `PF14` | `D4` | `GPIO_Output` | Active Piezo Buzzer | Audible hazard alarm |
| `PE11` | `D5` | `GPIO_Input` (`Pull-Up`) | Tactile Mute Pushbutton | Active-LOW transitions to `ALARM_MUTED` |

---

## Repository Structure

```text
stm32f767zi-iiot-air-quality-node/
├── firmware/    # STM32CubeIDE Embedded C source, headers & .ioc project files
├── images/      # Hardware prototype, OLED output, block diagram, flowchart & ThingSpeak charts
├── .gitignore
└── README.md
```

---

## Author

**Koushiik S** — IoT & Embedded Systems Intern, **ERNET India (IIITDM Kancheepuram)** *(July 2026)*
B.E. Electronics and Communication Engineering, KCG College of Technology, Chennai
- **GitHub:** [@Koushiik007](https://github.com/Koushiik007)
- **LinkedIn:** [koushiik-saravanan](https://www.linkedin.com/in/koushiik-saravanan-7a7851300/)
