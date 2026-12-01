/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/sys/printk.h>

#include <errno.h>
#include <stdint.h>

#define I2C_MASTER_NODE       DT_NODELABEL(lpi2c2)
#define I2C_TARGET_NODE       DT_NODELABEL(lpi2c5)

#define I2C_TARGET_ADDRESS    0x42
#define RX_BUFFER_SIZE        32
#define TRANSFER_SIZE         3

static const struct device *master_dev =
    DEVICE_DT_GET(I2C_MASTER_NODE);

static const struct device *target_dev =
    DEVICE_DT_GET(I2C_TARGET_NODE);

/* Shared with the target callbacks. */
static uint8_t target_rx_buffer[RX_BUFFER_SIZE];
static uint8_t target_rx_length;
static uint8_t target_read_index;

static int target_write_requested(struct i2c_target_config *config)
{
    ARG_UNUSED(config);

    target_rx_length = 0;
    return 0;
}

static int target_write_received(struct i2c_target_config *config,
                                 uint8_t value)
{
    ARG_UNUSED(config);

    if (target_rx_length >= sizeof(target_rx_buffer)) {
        return -ENOMEM;
    }

    target_rx_buffer[target_rx_length++] = value;
    return 0;
}

static int target_read_requested(struct i2c_target_config *config,
                                 uint8_t *value)
{
    ARG_UNUSED(config);

    target_read_index = 0;

    if (target_read_index < target_rx_length) {
        *value = target_rx_buffer[target_read_index++];
    } else {
        *value = 0xFF;
    }

    return 0;
}

static int target_read_processed(struct i2c_target_config *config,
                                 uint8_t *value)
{
    ARG_UNUSED(config);

    if (target_read_index < target_rx_length) {
        *value = target_rx_buffer[target_read_index++];
    } else {
        *value = 0xFF;
    }

    return 0;
}

static int target_stop(struct i2c_target_config *config)
{
    ARG_UNUSED(config);
    return 0;
}

static const struct i2c_target_callbacks target_callbacks = {
    .write_requested = target_write_requested,
    .write_received  = target_write_received,
    .read_requested  = target_read_requested,
    .read_processed  = target_read_processed,
    .stop            = target_stop,
};

static struct i2c_target_config target_config = {
    .address = I2C_TARGET_ADDRESS,
    .flags = 0,
    .callbacks = &target_callbacks,
};

int main(void)
{
    int ret;
    uint8_t tx_data[TRANSFER_SIZE] = {0x10, 0x20, 0x30};
    uint8_t rx_data[TRANSFER_SIZE];
    uint8_t counter = 0;

    printk("\nI2C Master + Target Dynamic Data Test\n");

    if (!device_is_ready(master_dev)) {
        printk("ERROR: Master is not ready\n");
        return 0;
    }

    if (!device_is_ready(target_dev)) {
        printk("ERROR: Target is not ready\n");
        return 0;
    }

    ret = i2c_target_register(target_dev, &target_config);
    if (ret != 0) {
        printk("ERROR: Target registration failed: %d\n", ret);
        return 0;
    }

    printk("Master ready\n");
    printk("Target registered at address 0x%02X\n",
           I2C_TARGET_ADDRESS);

    while (1) {
        tx_data[0] = counter;
        tx_data[1] = counter + 1;
        tx_data[2] = counter + 2;

        printk("\nMaster sending: %02X %02X %02X\n",
               tx_data[0], tx_data[1], tx_data[2]);

        ret = i2c_write(master_dev, tx_data, sizeof(tx_data),
                        I2C_TARGET_ADDRESS);

        if (ret != 0) {
            printk("ERROR: I2C write failed: %d\n", ret);
            k_sleep(K_SECONDS(2));
            continue;
        }

        printk("Master: write successful\n");

        k_sleep(K_MSEC(10));

        ret = i2c_read(master_dev, rx_data, sizeof(rx_data),
                       I2C_TARGET_ADDRESS);

        if (ret != 0) {
            printk("ERROR: I2C read failed: %d\n", ret);
            k_sleep(K_SECONDS(2));
            continue;
        }

        printk("Master received: %02X %02X %02X\n",
               rx_data[0], rx_data[1], rx_data[2]);

        if (rx_data[0] == tx_data[0] &&
            rx_data[1] == tx_data[1] &&
            rx_data[2] == tx_data[2]) {
            printk("PASS: Data matches\n");
        } else {
            printk("FAIL: Data mismatch\n");
        }

        counter += TRANSFER_SIZE;

        k_sleep(K_SECONDS(2));
    }

    return 0;
}
