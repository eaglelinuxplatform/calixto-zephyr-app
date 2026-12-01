/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>

// #include <zephyr/devicetree.h>
#include <drivers/rs_485.h>
#include <zephyr/drivers/uart.h>

#define RS485_NODE DT_NODELABEL(rs485_calixto_0)

void user_uart_callback(const struct device *dev, void *user_data)
{
    ARG_UNUSED(user_data);

    if (uart_irq_rx_ready(dev)) {
        uint8_t data;
        printk("RX data: ");
        while (uart_fifo_read(dev, &data, 1) == 1) {
            printk("%c", data);
        }
        printk("\n");
    }
}

int main(void)
{

    const struct device *rs485_dev = DEVICE_DT_GET(RS485_NODE);
    const struct device *uart_dev  = DEVICE_DT_GET(DT_BUS(RS485_NODE));

    if (!device_is_ready(rs485_dev)) {
        printk("RS-485 device not ready\n");
        return 1;
    }

    printk("RS-485 devices ready\n");

    struct uart_config config = {
        .baudrate  = 9600,
        .parity    = UART_CFG_PARITY_NONE,
        .stop_bits = UART_CFG_STOP_BITS_1,
        .data_bits = UART_CFG_DATA_BITS_8,
        .flow_ctrl = UART_CFG_FLOW_CTRL_NONE,
    };

    int ret = uart_configure(uart_dev, &config);
    if (ret < 0) {
        printk("Failed to configure UART: %d\n", ret);
        return 1;
    }

    ret = rs485_callback_register(rs485_dev, user_uart_callback, NULL);
    if(ret < 0) {
		if (ret == -ENOTSUP) {
			printk("Interrupt-driven UART API support not enabled\n");
		} else if (ret == -ENOSYS) {
			printk("UART device does not support interrupt-driven API\n");
		} else {
			printk("Error setting UART callback: %d\n", ret);
		}
		return 0;
    }

    const uint8_t data[] = "\nHello RS-485 from Calixto!\r\n";
    ret = rs485_transmit(rs485_dev, data, sizeof(data));
    if (ret < 0) {
        printk("Failed to transmit data over RS-485: %d\n", ret);
        return 1;
    }


    while(1){
        ret = rs485_transmit(rs485_dev, data, sizeof(data));
        if (ret < 0) {
            printk("Failed to transmit data over RS-485: %d\n", ret);
        }
        k_msleep(2000);
    }

	return 0;
}
