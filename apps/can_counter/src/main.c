/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>
#include <zephyr/sys/printk.h>

#include <errno.h>
#include <stdint.h>

#define CAN_BITRATE       1000000U
#define CAN_MSG_ID        0x123U
#define CAN_DLC           8U
#define TX_INTERVAL_MS    1000U

const struct device *const can_dev =
    DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));

CAN_MSGQ_DEFINE(can_rx_msgq, 10);

int main(void)
{
    int ret;
    int filter_id;
    uint8_t counter = 0U;

    const struct can_filter rx_filter = {
        .flags = 0U,
        .id = CAN_MSG_ID,
        .mask = CAN_STD_ID_MASK,
    };

    struct can_frame tx_frame = {
        .flags = 0U,
        .id = CAN_MSG_ID,
        .dlc = CAN_DLC,
    };

    struct can_frame rx_frame;

    if (!device_is_ready(can_dev)) {
        printk("CAN device is not ready\n");
        return 0;
    }

    /* Configure CAN bitrate to 1 Mbps */
    ret = can_set_bitrate(can_dev, CAN_BITRATE);
    if (ret != 0) {
        printk("Failed to set CAN bitrate: %d\n", ret);
        return 0;
    }

    /* Register receive filter */
    filter_id = can_add_rx_filter_msgq(
        can_dev, &can_rx_msgq, &rx_filter);

    if (filter_id < 0) {
        printk("Failed to add CAN RX filter: %d\n", filter_id);
        return 0;
    }

    /* Start CAN controller */
    ret = can_start(can_dev);
    if (ret != 0) {
        printk("Failed to start CAN controller: %d\n", ret);
        return 0;
    }

    printk("CAN transmit/receive test started\n");
    printk("CAN bitrate: 1 Mbps\n");
    printk("CAN ID: 0x%03X\n", CAN_MSG_ID);

    while (1) {
        /* Prepare transmit payload */
        tx_frame.data[0] = counter++;
        tx_frame.data[1] = 0x11;
        tx_frame.data[2] = 0x22;
        tx_frame.data[3] = 0x33;
        tx_frame.data[4] = 0x44;
        tx_frame.data[5] = 0x55;
        tx_frame.data[6] = 0x66;
        tx_frame.data[7] = 0x77;

        /* Transmit CAN frame */
        ret = can_send(can_dev, &tx_frame, K_MSEC(100),
                       NULL, NULL);

        if (ret == 0) {
            printk("TX: ID=0x%03X DLC=%u DATA=",
                   tx_frame.id, tx_frame.dlc);

            for (int i = 0; i < tx_frame.dlc; i++) {
                printk("%02X ", tx_frame.data[i]);
            }

            printk("\n");
        } else {
            printk("CAN TX failed: %d\n", ret);
        }

        while (k_msgq_get(&can_rx_msgq, &rx_frame,
                          K_NO_WAIT) == 0) {
            printk("RX: ID=0x%03X DLC=%u DATA=",
                   rx_frame.id, rx_frame.dlc);

            for (int i = 0; i < rx_frame.dlc; i++) {
                printk("%02X ", rx_frame.data[i]);
            }

            printk("\n");
        }

        k_sleep(K_MSEC(TX_INTERVAL_MS));
    }

    return 0;
}