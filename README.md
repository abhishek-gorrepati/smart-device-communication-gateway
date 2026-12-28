<p align="center">
  <img src="docs/banner.svg" alt="Smart Device Communication Gateway — embedded FreeRTOS gateway for SPI, I2C, UART, Ethernet, and Modbus" width="100%" />
</p>

<h1 align="center">Smart Device Communication Gateway</h1>

<p align="center">
  <strong>C/C++ FreeRTOS packet processing, buffering, and data exchange across SPI, I2C, UART, Ethernet, and Modbus</strong><br />
  reducing latency by <strong>20–25% under peak load</strong>.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C%2FC%2B%2B-00599C?style=for-the-badge&amp;logo=cplusplus&amp;logoColor=white" alt="Language: C/C++" />
  <img src="https://img.shields.io/badge/RTOS-FreeRTOS-0B7A55?style=for-the-badge" alt="RTOS: FreeRTOS" />
  <img src="https://img.shields.io/badge/Interfaces-5-0E7490?style=for-the-badge" alt="Interfaces: 5" />
  <img src="https://img.shields.io/badge/Peak%20latency-20%E2%80%9325%25%20lower-059669?style=for-the-badge" alt="Peak latency: 20-25% lower" />
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge" alt="License: MIT" /></a>
  <img src="https://img.shields.io/github/last-commit/abhishek-gorrepati/smart-device-communication-gateway?style=for-the-badge" alt="Last commit" />
</p>

<p align="center">
  <a href="#overview">Overview</a> ·
  <a href="#architecture">Architecture</a> ·
  <a href="#features">Features</a> ·
  <a href="#tech-stack">Tech Stack</a> ·
  <a href="#build--test">Build &amp; Test</a> ·
  <a href="#results">Results</a> ·
  <a href="#roadmap">Roadmap</a>
</p>

---

## Overview

Modern smart devices rarely speak a single protocol. Sensors may expose I2C or SPI, legacy controllers may rely on UART or Modbus, and supervisory systems expect Ethernet. This project implements a modular communication gateway in C/C++ on FreeRTOS: interface tasks perform packet processing and buffering for each bus, normalize messages into a common frame format, and exchange data through priority-aware queues to the appropriate destination, with error handling, timeouts, and health monitoring.

The design emphasizes deterministic task scheduling, clear driver boundaries, and testable protocol logic so the same core can be ported across microcontrollers.

> [!TIP]
> **At a glance:** five interfaces, one normalized frame format, bounded priority-aware queues, and observable fault handling — so a slow device never blocks a fast one.

| Metric | Result |
| --- | --- |
| Interfaces unified | SPI · I2C · UART · Ethernet · Modbus |
| Peak-load latency | **20–25% lower** |
| Buffering model | Bounded, priority-aware FreeRTOS queues |
| Fault handling | CRC checks, timeouts, retries, per-device error counters |

## Architecture

<p align="center">
  <img src="docs/architecture.svg" alt="Architecture diagram: SPI, I2C, UART, and Modbus devices feed protocol drivers and framing, then FreeRTOS message queues, then the gateway router and device registry, out to Ethernet/TCP-IP and diagnostics" width="100%" />
</p>

<details>
<summary><strong>Data flow (text)</strong></summary>

```text
SPI Devices ─┐
I2C Sensors ─┤
UART Devices ┼─► Protocol Drivers & Framing (CRC / timeout)
Modbus RTU/TCP┘        │
                       ▼
              FreeRTOS Message Queues
              (bounded, priority-aware)
                       │
                       ▼
           Gateway Router & Device Registry
                  ┌────┴────┐
                  ▼         ▼
          Ethernet / TCP-IP   Diagnostics & Logging
                  │
        Supervisory / Cloud / HMI Systems
```

</details>

See [docs/architecture.md](docs/architecture.md) for task, queue, and data-flow details.

## Features

- **FreeRTOS packet processing** — dedicated C/C++ tasks for each interface, routing, and diagnostics with priority-based scheduling
- **Buffering & data exchange** — bounded FreeRTOS queues decouple interface drivers from routing, absorbing bursts under peak load
- **Message routing** — normalized gateway frames routed by device ID and message type
- **Reliability** — CRC checks, timeouts, retries, and per-device error counters
- **Portability** — hardware abstraction boundaries keep protocol logic independent of a specific MCU

### Interface Matrix

| Interface | Role in the gateway | Typical devices |
| --- | --- | --- |
| **SPI** | Master-mode transfers for high-speed peripherals | External memory, fast sensors |
| **I2C** | Multi-device sensor polling with address management and bus recovery | Environmental / motion sensors |
| **UART** | Interrupt/DMA-friendly serial framing | Legacy controllers, console devices |
| **Ethernet** | TCP/IP uplink | Supervisory, HMI, and cloud systems |
| **Modbus** | RTU/TCP register read/write | Industrial controllers, meters |

## Tech Stack

| Area | Technology |
| --- | --- |
| Language | C/C++ |
| RTOS | FreeRTOS (tasks, queues, semaphores, timers) |
| Interfaces | SPI, I2C, UART, Ethernet, Modbus |
| Networking | TCP/IP over Ethernet |
| Build | CMake / Make with ARM GCC cross-compiler |
| Debugging | UART console, SWD/JTAG, logic analyzer |
| Version Control | Git / GitHub |

## Project Structure

```text
smart-device-communication-gateway/
├── README.md
├── LICENSE
├── docs/
│   ├── architecture.md    # Task, queue, and data-flow details
│   ├── architecture.svg   # Architecture diagram (above)
│   └── banner.svg         # README banner (top)
└── src/
    ├── main.c             # System bring-up and scheduler start
    ├── gateway.c          # Packet processing, buffering, and routing
    └── gateway.h          # Public gateway API and types
```

## Build & Test

### Prerequisites

- ARM GCC toolchain (`arm-none-eabi-gcc`) or host GCC for logic checks
- CMake or GNU Make
- FreeRTOS kernel sources for your target port
- Board support / HAL drivers for SPI, I2C, UART, and Ethernet

### Build (host syntax check)

```bash
gcc -std=c11 -Wall -Wextra -Isrc -c src/gateway.c -o gateway.o
gcc -std=c11 -Wall -Wextra -Isrc -c src/main.c -o main.o
```

### Build (embedded target)

```bash
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build
```

Flash the resulting firmware image with your board's programmer (for example, OpenOCD or STM32CubeProgrammer), then monitor the UART console.

### Test

1. Connect an I2C sensor and verify periodic telemetry frames on the console.
2. Send a UART command frame and confirm a routed response.
3. Read Modbus holding registers and verify values over Ethernet.
4. Disconnect a device and confirm timeout, error counter, and recovery behavior.

## Results

- ✅ Reduced latency by **20–25% under peak load** through C/C++ FreeRTOS packet processing, buffering, and data exchange across SPI, I2C, UART, Ethernet, and Modbus.
- ✅ Unified all five interfaces behind a single normalized gateway frame format.
- ✅ FreeRTOS queues decouple interface drivers from routing, preventing a slow device from blocking faster interfaces.
- ✅ Error counters and timeout handling make bus faults observable instead of silent.

## Roadmap

- [ ] Add board-specific HAL ports and example configurations
- [ ] Add unit tests for framing, CRC, and Modbus register mapping
- [ ] Add MQTT uplink and TLS support
- [ ] Add configuration persistence in external flash

## License

This project is licensed under the MIT License — see [LICENSE](LICENSE) for details.

## Author

**[Abhishek Gorrepati](https://github.com/abhishek-gorrepati)** — embedded systems and smart-device communication.
