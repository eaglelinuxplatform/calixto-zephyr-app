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

#include <stdint.h>

#define UART_DEVICE_NODE DT_ALIAS(uart_test)
#define RX_QUEUE_SIZE    128

static const struct device *uart_dev;

K_MSGQ_DEFINE(rx_msgq, sizeof(uint8_t), RX_QUEUE_SIZE, 1);

static void uart_rx_callback(const struct device *dev,
                             void *user_data)
{
    uint8_t rx_data[16];

    ARG_UNUSED(user_data);

    if (!uart_irq_update(dev)) {
        return;
    }

    while (uart_irq_is_pending(dev)) {
        if (!uart_irq_rx_ready(dev)) {
            break;
        }

        int len = uart_fifo_read(dev, rx_data, sizeof(rx_data));

        if (len <= 0) {
            break;
        }

        for (int i = 0; i < len; i++) {
            (void)k_msgq_put(&rx_msgq, &rx_data[i], K_NO_WAIT);
        }
    }
}

int main(void)
{
    uint8_t rx_char;

    uart_dev = DEVICE_DT_GET(UART_DEVICE_NODE);

    if (!device_is_ready(uart_dev)) {
        printk("ERROR: UART device is not ready\r\n");
        return -1;
    }

    printk("\r\nUART INTERRUPT TEST\r\n");
    printk("Type characters to test interrupt-driven RX.\r\n");

    int ret = uart_irq_callback_user_data_set(
        uart_dev,
        uart_rx_callback,
        NULL);

    if (ret < 0) {
        printk("ERROR: UART interrupt callback setup failed: %d\r\n",
               ret);
        return -1;
    }

    uart_irq_rx_enable(uart_dev);

    while (1) {

        if (k_msgq_get(&rx_msgq, &rx_char, K_FOREVER) == 0) {
            uart_poll_out(uart_dev, rx_char);
        }
    }

    return 0;
}