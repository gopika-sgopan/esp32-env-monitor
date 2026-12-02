# ESP32 Environmental Monitor (ESP-IDF + FreeRTOS)

Real-time temperature, humidity and gas/smoke monitor on the ESP32, written in **Embedded C with ESP-IDF and FreeRTOS**.
It reads a **DHT11** (through a bit-banged single-wire driver I wrote myself) and an **MQ-2** gas sensor (through the ADC), drives a **DC fan with PWM** based on temperature, raises **LED and buzzer alarms** on gas or over-temperature, and keeps the last 32 readings in a **circular buffer log**.

![Language](https://img.shields.io/badge/language-C-blue) ![Framework](https://img.shields.io/badge/framework-ESP--IDF-red) ![RTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green) ![MCU](https://img.shields.io/badge/MCU-ESP32-black)

---

## Features

- **Custom DHT11 driver (no library):** bit-banged single-wire protocol with microsecond timing, a timeout on every edge, and **checksum validation**. The timing-critical 40-bit read runs inside a critical section, so interrupts can't stretch the pulses.
- **MQ-2 gas/smoke sensing:** ADC1 one-shot driver, **16-sample averaging** to reduce noise, and a 60 s warm-up period during which gas alarms are ignored.
- **Temperature-based fan control:** fan off below 30 °C, linear ramp from 40 % to 100 % duty between 30 °C and 36 °C, and a minimum-duty clamp so the motor always starts.
- **Safety override:** on a gas alert the fan goes to 100 % to ventilate, regardless of temperature.
- **Alarms:** green LED when OK; red LED and a beeping buzzer on gas or ≥ 40 °C.
- **Circular buffer data log:** a fixed-size ring of the last 32 samples with timestamps. When full it overwrites the oldest sample, and it is dumped over UART every 10 samples.
- **FreeRTOS design:** two tasks share data through a 1-item queue (`xQueueOverwrite` / `xQueuePeek`), so the control loop always sees the newest sample without blocking.

## Architecture

The firmware is split into three layers, so the hardware details stay out of the application logic:

```
┌──────────────────────────── app/ ─────────────────────────────┐
│  main.c          sensor_task (2 s)  ──► 1-item queue ──► control_task (500 ms)
│                  thresholds, fan curve, alarm logic           │
│  ring_buffer.c   circular log of last 32 samples              │
└───────────────────────────────┬───────────────────────────────┘
┌────────────────────────── middleware/ ────────────────────────┐
│  dht11.c         bit-banged single-wire driver + checksum     │
│  mq2.c           ADC one-shot reads, 16-sample averaging      │
│  actuators.c     fan %, LEDs, buzzer (min-duty clamp)         │
└───────────────────────────────┬───────────────────────────────┘
┌──────────────────────────── drivers/ ─────────────────────────┐
│  hal_gpio.c      output init / write                          │
│  hal_pwm.c       LEDC timer + channel, duty in percent        │
└───────────────────────────────┬───────────────────────────────┘
                          ESP-IDF drivers
```

| Task | Period | Priority | Job |
|---|---|---|---|
| `sensor_task` | 2000 ms | 5 | Read DHT11 + MQ-2, push to ring buffer, publish newest sample to queue, UART log |
| `control_task` | 500 ms | 4 | Apply fan curve, gas/temperature alarms, LED and buzzer pattern |

All pins, thresholds and timings are in one place: [`main/app_config.h`](main/app_config.h).

## Hardware

| Part | ESP32 pin | Notes |
|---|---|---|
| DHT11 data | GPIO4 | 10 kΩ pull-up to 3.3 V for a bare sensor (3-pin modules already have one) |
| MQ-2 AO | GPIO34 (ADC1_CH6) | Through a divider: AO → 2.2 kΩ → GPIO34 → 1 kΩ → GND, to keep the 5 V sensor output inside the ESP32's ADC range |
| Fan motor | GPIO18 (LEDC PWM, 2 kHz) | GPIO18 → 330 Ω → BC547 base; emitter → GND; collector → motor (−); motor (+) → 5 V; **1N4007 flyback diode** across the motor |
| Buzzer | GPIO27 | Through a BC547 with a 1 kΩ base resistor (or direct with 330 Ω, lower volume) |
| Green LED | GPIO25 | 220 Ω series resistor |
| Red LED | GPIO26 | 220–330 Ω series resistor |

All grounds are common.

## Project structure

```
env_monitor/
├── CMakeLists.txt
└── main/
    ├── CMakeLists.txt
    ├── app_config.h            # pins, thresholds, timing
    ├── app/
    │   ├── main.c              # FreeRTOS tasks, control logic
    │   └── ring_buffer.c/.h    # circular sample log
    ├── middleware/
    │   ├── dht11.c/.h          # bit-banged DHT11 driver
    │   ├── mq2.c/.h            # MQ-2 ADC reading
    │   └── actuators.c/.h      # fan / LEDs / buzzer
    └── drivers/
        ├── hal_gpio.c/.h       # GPIO HAL
        └── hal_pwm.c/.h        # LEDC PWM HAL
```

## Build and flash

Requires ESP-IDF v5.x.

```bash
idf.py set-target esp32
idf.py build flash monitor
```

Serial output format (values are examples):

```
I (2512) env_mon: T=29C H=64% gas_raw=812
I (4522) env_mon: T=29C H=64% gas_raw=815
...
I (20612) env_mon: ---- log dump (10 samples, oldest first) ----
```

## Calibrating the MQ-2

MQ-2 readings are **relative levels, not calibrated ppm**.

1. Power on and let the sensor warm up for a few minutes in clean air.
2. Note the `gas_raw` baseline on the serial monitor.
3. Expose it to gas or smoke (for example, a lighter's gas without a flame) and note the peak.
4. Set `GAS_ALERT_RAW` in `main/app_config.h` between the baseline and the peak.

The DHT11 is accurate to about ±2 °C and ±5 %RH, and this driver reports whole degrees and whole percent.

## What I learned

- Writing a timing-critical protocol driver by hand: reading a datasheet's timing diagram, measuring pulse widths with `esp_timer`, and why the read needs a critical section.
- Separating hardware access (HAL), device drivers and application logic, so a sensor or MCU can change without rewriting the control code.
- Sharing data safely between FreeRTOS tasks with a queue instead of global variables.
- Interfacing real loads: transistor drivers, flyback diodes and voltage dividers for ADC inputs.

## Possible improvements

- Count only successful ADC samples when averaging the MQ-2.
- Add hysteresis to the alarm and fan thresholds so they don't chatter near the limits.
- Publish readings to the cloud over Wi-Fi (MQTT or HTTP).
- Replace the DHT11 with a DHT22 or SHT31 for decimal precision.
