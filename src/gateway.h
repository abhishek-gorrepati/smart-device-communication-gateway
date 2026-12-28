/*
 * gateway.h - Smart Device Communication Gateway public API
 *
 * Normalizes traffic from SPI, I2C, UART, Ethernet, and Modbus
 * devices into a common frame format for routing under FreeRTOS.
 */
#ifndef GATEWAY_H
#define GATEWAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GATEWAY_MAX_PAYLOAD 256U
#define GATEWAY_MAX_DEVICES 32U

typedef enum {
    GATEWAY_IF_SPI = 0,
    GATEWAY_IF_I2C,
    GATEWAY_IF_UART,
    GATEWAY_IF_ETHERNET,
    GATEWAY_IF_MODBUS,
    GATEWAY_IF_COUNT
} gateway_interface_t;

typedef enum {
    GATEWAY_MSG_TELEMETRY = 0,
    GATEWAY_MSG_COMMAND,
    GATEWAY_MSG_RESPONSE,
    GATEWAY_MSG_DIAGNOSTIC
} gateway_message_type_t;

typedef enum {
    GATEWAY_OK = 0,
    GATEWAY_ERR_INVALID_ARG = -1,
    GATEWAY_ERR_QUEUE_FULL = -2,
    GATEWAY_ERR_TIMEOUT = -3,
    GATEWAY_ERR_CRC = -4,
    GATEWAY_ERR_NOT_FOUND = -5
} gateway_status_t;

typedef struct {
    uint16_t device_id;
    gateway_interface_t source;
    gateway_interface_t destination;
    gateway_message_type_t type;
    uint16_t length;
    uint8_t payload[GATEWAY_MAX_PAYLOAD];
    uint16_t crc16;
} gateway_frame_t;

typedef struct {
    uint16_t device_id;
    gateway_interface_t interface;
    uint8_t address;      /* I2C address, Modbus unit ID, or SPI chip-select index. */
    bool online;
    uint32_t rx_count;
    uint32_t tx_count;
    uint32_t error_count;
} gateway_device_t;

/* Initialize the device registry and routing state. */
gateway_status_t gateway_init(void);

/* Register a device so frames can be routed to and from it. */
gateway_status_t gateway_register_device(const gateway_device_t *device);

/* Look up a registered device by ID. Returns NULL when not found. */
gateway_device_t *gateway_find_device(uint16_t device_id);

/* Validate a frame (length bounds and CRC-16) before routing. */
gateway_status_t gateway_validate_frame(const gateway_frame_t *frame);

/* Route a validated frame toward its destination interface. */
gateway_status_t gateway_route_frame(const gateway_frame_t *frame);

/* Compute the CRC-16/CCITT-FALSE used by gateway frames. */
uint16_t gateway_crc16(const uint8_t *data, size_t length);

/* Human-readable interface name, e.g. "I2C" or "Modbus". */
const char *gateway_interface_name(gateway_interface_t interface);

#ifdef __cplusplus
}
#endif

#endif /* GATEWAY_H */
