
/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#define SPI_NODE DT_NODELABEL(lpspi3)
#define TRANSFER_SIZE 8

static const struct device *spi_dev = DEVICE_DT_GET(SPI_NODE);

static uint8_t tx_data[TRANSFER_SIZE] = {
    0x10, 0x20, 0x30, 0x40,
    0x50, 0x60, 0x70, 0x80
};

static uint8_t rx_data[TRANSFER_SIZE];

static const struct spi_config spi_cfg = {
    .frequency = 100000,
    .operation = SPI_OP_MODE_MASTER |
                 SPI_WORD_SET(8) |
                 SPI_TRANSFER_MSB,
    .slave = 0,
};

int main(void)
{
    printk("\nSPI Master Application\n");

    if (!device_is_ready(spi_dev)) {
        printk("ERROR: LPSPI3 is not ready\n");
        return 0;
    }

    printk("LPSPI3 ready\n");

    while (1) {
        struct spi_buf tx_buf = {
            .buf = tx_data,
            .len = sizeof(tx_data),
        };

        struct spi_buf rx_buf = {
            .buf = rx_data,
            .len = sizeof(rx_data),
        };

        const struct spi_buf_set tx_set = {
            .buffers = &tx_buf,
            .count = 1,
        };

        const struct spi_buf_set rx_set = {
            .buffers = &rx_buf,
            .count = 1,
        };

        int ret = spi_transceive(spi_dev, &spi_cfg,
                                 &tx_set, &rx_set);

        if (ret == 0) {
            printk("RX:");
            for (int i = 0; i < TRANSFER_SIZE; i++) {
                printk(" %02X", rx_data[i]);
            }
            printk("\n");
        } else {
            printk("SPI transfer failed: %d\n", ret);
        }

        k_sleep(K_MSEC(1000));
    }

    return 0;
}