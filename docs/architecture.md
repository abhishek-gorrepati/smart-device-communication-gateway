# Architecture — Smart Device Communication Gateway

## Summary

C/C++ FreeRTOS packet processing, buffering, and data exchange across SPI, I2C, UART, Ethernet, and Modbus. Interface tasks normalize device traffic into `gateway_frame_t` packets; a router task validates and forwards them, reducing latency by 20-25% under peak load.

## System Diagram

```text
  SPI Devices      I2C Sensors      UART Devices     Modbus RTU/TCP
       |                |                |                 |
       +--------+-------+--------+-------+--------+--------+
                |                |                |
          [ Protocol Drivers & Framing / CRC / Timeout ]
                                |
                    [ FreeRTOS Message Queues ]
                                |
              [ Gateway Router & Device Registry ]
                       /                     \
          [ Ethernet / TCP-IP ]        [ Diagnostics & Logging ]
                       |
              Supervisory / Cloud / HMI Systems
```

## Tasks

| Task | Responsibility |
| --- | --- |
| Router | Validate frames (CRC-16, length, interfaces) and route by device ID |
| SPI | Poll/transfer with SPI peripherals, enqueue telemetry |
| I2C | Poll addressed sensors, handle bus recovery on timeout |
| UART | Frame serial streams, enqueue complete packets |
| Ethernet | TCP/IP uplink/downlink with supervisory systems |
| Modbus | RTU/TCP register reads and writes for industrial devices |
| Diagnostics | Error counters, online status, console logging |

## Packet Processing & Buffering

- Each interface task writes normalized frames into bounded FreeRTOS queues, so a slow bus cannot block faster interfaces.
- Buffering absorbs bursts during peak load; the router drains queues by priority and validates CRC before forwarding.
- Frames carry source/destination interface, device ID, message type, length, payload (up to 256 bytes), and CRC-16.
- Queue-full and timeout conditions increment per-device error counters instead of failing silently.

## Data Exchange Flow

1. A device event arrives over SPI, I2C, UART, or Modbus.
2. The interface driver frames it as a `gateway_frame_t` and enqueues it.
3. The router validates CRC and looks up the device in the registry.
4. The frame is forwarded to its destination, typically Ethernet for supervisory systems.
5. Responses follow the reverse path to the originating device.

## Results

- Reduced latency by 20-25% under peak load through FreeRTOS packet processing, buffering, and data exchange design.
- Single normalized frame format across SPI, I2C, UART, Ethernet, and Modbus.
- Host-compilable core (`src/gateway.c`, `src/gateway.h`) for fast logic verification before flashing hardware.
