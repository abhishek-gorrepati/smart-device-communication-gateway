/*
 * gateway.c - Smart Device Communication Gateway core logic
 *
 * Board drivers (SPI/I2C/UART/Ethernet/Modbus) enqueue normalized
 * frames from their FreeRTOS tasks; this module validates and
 * routes them while tracking per-device health counters.
 */
#include "gateway.h"

#include <string.h>

static gateway_device_t devices[GATEWAY_MAX_DEVICES];
static size_t device_count;

uint16_t gateway_crc16(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFFU;
    if (data == NULL) {
        return crc;
    }
    for (size_t i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U)
                                  : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

gateway_status_t gateway_init(void)
{
    memset(devices, 0, sizeof(devices));
    device_count = 0;
    return GATEWAY_OK;
}

gateway_status_t gateway_register_device(const gateway_device_t *device)
{
    if (device == NULL || device->interface >= GATEWAY_IF_COUNT) {
        return GATEWAY_ERR_INVALID_ARG;
    }
    if (gateway_find_device(device->device_id) != NULL) {
        return GATEWAY_ERR_INVALID_ARG; /* Duplicate device ID. */
    }
    if (device_count >= GATEWAY_MAX_DEVICES) {
        return GATEWAY_ERR_QUEUE_FULL;
    }
    devices[device_count++] = *device;
    return GATEWAY_OK;
}

gateway_device_t *gateway_find_device(uint16_t device_id)
{
    for (size_t i = 0; i < device_count; i++) {
        if (devices[i].device_id == device_id) {
            return &devices[i];
        }
    }
    return NULL;
}

gateway_status_t gateway_validate_frame(const gateway_frame_t *frame)
{
    if (frame == NULL || frame->length > GATEWAY_MAX_PAYLOAD ||
        frame->source >= GATEWAY_IF_COUNT ||
        frame->destination >= GATEWAY_IF_COUNT) {
        return GATEWAY_ERR_INVALID_ARG;
    }
    if (gateway_crc16(frame->payload, frame->length) != frame->crc16) {
        return GATEWAY_ERR_CRC;
    }
    return GATEWAY_OK;
}

gateway_status_t gateway_route_frame(const gateway_frame_t *frame)
{
    gateway_status_t status = gateway_validate_frame(frame);
    if (status != GATEWAY_OK) {
        gateway_device_t *sender = gateway_find_device(frame ? frame->device_id : 0);
        if (sender != NULL) {
            sender->error_count++;
        }
        return status;
    }

    gateway_device_t *device = gateway_find_device(frame->device_id);
    if (device == NULL) {
        return GATEWAY_ERR_NOT_FOUND;
    }

    /*
     * Hand-off point: on target, enqueue the frame to the FreeRTOS
     * queue owned by frame->destination (SPI/I2C/UART/Ethernet/
     * Modbus TX task) with a bounded timeout, and return
     * GATEWAY_ERR_QUEUE_FULL or GATEWAY_ERR_TIMEOUT on failure.
     */
    device->rx_count++;
    device->tx_count++;
    device->online = true;
    return GATEWAY_OK;
}

const char *gateway_interface_name(gateway_interface_t interface)
{
    static const char *const names[GATEWAY_IF_COUNT] = {
        "SPI", "I2C", "UART", "Ethernet", "Modbus"
    };
    return (interface < GATEWAY_IF_COUNT) ? names[interface] : "Unknown";
}
