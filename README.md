# ESP32 Embedded Systems & FreeRTOS Labs (ESP-IDF)

A collection of bare-metal and RTOS firmware implementations for the **ESP32** microcontroller developed in **C** using the official **Espressif IoT Development Framework (ESP-IDF)** and **FreeRTOS**.

## Labs Overview

| Folder | Module | Key Concepts & Peripherals |
|---|---|---|
| `01-freertos-traffic-light-fsm` | **Traffic Light Finite State Machine** | `xTaskCreatePinnedToCore`, `vTaskSuspend`/`vTaskResume`, `IRAM_ATTR` GPIO interrupts, non-blocking state machine |
| `02-concurrent-sensors-ultrasonic-ir` | **Concurrent Multi-Sensor Acquisition** | Dual FreeRTOS tasks, HC-SR04 microsecond timing (`esp_timer_get_time`), 12-bit ADC (`adc1_get_raw`) + digital IR sensing |
| `03-hardware-timer-oneshot` | **One-Shot Hardware Timer Controller** | `TIMER_GROUP_0` prescaler configuration (80 MHz base clock), dynamic alarm reconfiguration, ISR callbacks |
| `04-hardware-timer-periodic` | **Periodic Auto-Reload Hardware Timer** | Hardware timer interrupts with `auto_reload` enabled for deterministic GPIO toggling |
| `05-gpio-edge-interrupts` | **Rising & Falling Edge GPIO Interrupts** | `GPIO_INTR_POSEDGE` & `GPIO_INTR_NEGEDGE` hardware interrupts with internal pull-up/pull-down resistors |

## Tech Stack

- **Microcontroller:** ESP32 (Xtensa Dual-Core)
- **Framework:** ESP-IDF (C)
- **RTOS:** FreeRTOS (Multi-core task pinning, task suspension/resumption, deterministic delays)
- **Peripherals:** GPIO, Hardware Timers (`driver/timer.h`), ADC1 (12-bit), External Interrupts (ISR)

## Author

**Alejandro Castro**

Computer Engineer focused on software engineering, embedded systems, robotics, and simulation.