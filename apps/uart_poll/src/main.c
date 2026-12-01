/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

#define UART_DEVICE_NODE DT_ALIAS(uart_test)

static const struct device *uart_dev;

int main(void)
{
    uint8_t rx_char;

    const char *message =
        "\r\nUART POLLING TEST\r\n"
        "Type characters to test UART RX and TX.\r\n";

    uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);

    if (!device_is_ready(uart_dev)) {
        printk("ERROR: UART device is not ready\r\n");
        return -1;
    }

    printk("UART polling application started\r\n");

    while (*message != '\0') {
        uart_poll_out(uart_dev, *message++);
    }

    while (1) {

        if (uart_poll_in(uart_dev, &rx_char) == 0) {
            uart_poll_out(uart_dev, rx_char);
        }

        k_sleep(K_MSEC(1));
    }

    return 0;
}