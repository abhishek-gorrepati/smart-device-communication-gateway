/*
 * main.c - Smart Device Communication Gateway entry point
 *
 * C/C++ FreeRTOS packet processing, buffering, and data exchange
 * across SPI, I2C, UART, Ethernet, and Modbus interfaces.
 *
 * On target, board bring-up creates one FreeRTOS task per
 * interface plus a router task, then starts the scheduler.
 * The host-compilable path below exercises the gateway core.
 */
#include "gateway.h"

#include <stdio.h>
#include <string.h>

#ifdef GATEWAY_FREERTOS_TARGET
#include "FreeRTOS.h"
#include "task.h"

static void gateway_router_task(void *argument);
static void spi_task(void *argument);
static void i2c_task(void *argument);
static void uart_task(void *argument);
static void ethernet_task(void *argument);
static void modbus_task(void *argument);
#endif

static void register_demo_devices(void)
{
    const gateway_device_t devices[] = {
        {1, GATEWAY_IF_I2C, 0x48, true, 0, 0, 0},      /* Temperature sensor. */
        {2, GATEWAY_IF_SPI, 0, true, 0, 0, 0},         /* SPI peripheral. */
        {3, GATEWAY_IF_UART, 0, true, 0, 0, 0},        /* UART controller. */
        {4, GATEWAY_IF_MODBUS, 7, true, 0, 0, 0},      /* Modbus unit 7. */
        {5, GATEWAY_IF_ETHERNET, 0, true, 0, 0, 0},    /* Ethernet uplink. */
    };
    for (size_t i = 0; i < sizeof(devices) / sizeof(devices[0]); i++) {
        (void)gateway_register_device(&devices[i]);
    }
}

int main(void)
{
    gateway_init();
    register_demo_devices();

#ifdef GATEWAY_FREERTOS_TARGET
    xTaskCreate(gateway_router_task, "router", 1024, NULL, 3, NULL);
    xTaskCreate(spi_task, "spi", 512, NULL, 2, NULL);
    xTaskCreate(i2c_task, "i2c", 512, NULL, 2, NULL);
    xTaskCreate(uart_task, "uart", 512, NULL, 2, NULL);
    xTaskCreate(ethernet_task, "ethernet", 1024, NULL, 2, NULL);
    xTaskCreate(modbus_task, "modbus", 512, NULL, 2, NULL);
    vTaskStartScheduler();
    for (;;) {
    }
#else
    gateway_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    frame.device_id = 1;
    frame.source = GATEWAY_IF_I2C;
    frame.destination = GATEWAY_IF_ETHERNET;
    frame.type = GATEWAY_MSG_TELEMETRY;
    memcpy(frame.payload, "temp=24.5C", 10);
    frame.length = 10;
    frame.crc16 = gateway_crc16(frame.payload, frame.length);

    gateway_status_t status = gateway_route_frame(&frame);
    printf("Smart Device Communication Gateway: %s -> %s (%s)\n",
           gateway_interface_name(frame.source),
           gateway_interface_name(frame.destination),
           status == GATEWAY_OK ? "routed" : "error");
    return status == GATEWAY_OK ? 0 : 1;
#endif
}
