/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#ifndef __ZEPHYR__

#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#else

#include <zephyr/net/socket.h>
#include <zephyr/kernel.h>
#include <zephyr/net/phy.h>


#endif

#define BIND_PORT 4242


#include <zephyr/net/net_if.h>
#include <zephyr/device.h>

#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/mii.h>


LOG_MODULE_REGISTER(socket_echo, LOG_LEVEL_INF);


static void eth_phy_link_cb(const struct device *dev,
			     struct phy_link_state *state,
			     void *user_data)
{
	if (state->is_up) {
		printk("PHY link UP - %s Mb, %s duplex\n",
			PHY_LINK_IS_SPEED_100M(state->speed) ? "100" : "10",
			PHY_LINK_IS_FULL_DUPLEX(state->speed) ? "full" : "half");
	} else {
		printk("PHY link DOWN\n");
	}
}

static const struct device *phy_dev;
uint32_t val = 0;

void app_init_phy_monitoring(void)
{

#ifdef CONFIG_BOARD_IMXRT1176_SOM_MIMXRT1176_CM7
    phy_dev = DEVICE_DT_GET(DT_NODELABEL(dp83822));
#else
    phy_dev = DEVICE_DT_GET(DT_NODELABEL(phy));
#endif

	if (!device_is_ready(phy_dev)) {
		printk("PHY device not ready\n");
		return;
	}

	phy_link_callback_set(phy_dev, eth_phy_link_cb, NULL);
}

int main(void)
{
	app_init_phy_monitoring();

	int ret = phy_read(phy_dev, MII_BMSR, &val);
	if (ret == 0) {
		LOG_INF("[PHY] BMSR = 0x%04X", val);
		LOG_INF("[PHY]   Link status   : %s", (val & BIT(2))  ? "UP"  : "DOWN");
		LOG_INF("[PHY]   Auto-neg done : %s", (val & BIT(5))  ? "YES" : "NO (still negotiating)");
		LOG_INF("[PHY]   100Base-TX FD : %s", (val & BIT(14)) ? "capable" : "not advertised");
		LOG_INF("[PHY]   10Base-T FD   : %s", (val & BIT(12)) ? "capable" : "not advertised");
	}

	int serv;
	struct sockaddr_in bind_addr = {
		.sin_family = AF_INET,
		.sin_addr.s_addr = htonl(INADDR_ANY),
		.sin_port = htons(BIND_PORT),
	};

	serv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	static int counter = 0;
	if (serv < 0) {
		printf("error: socket: %d\n", errno);
		exit(1);
	}


	if (bind(serv, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
		printf("error: bind: %d\n", errno);
		exit(1);
	}

	if (listen(serv, 5) < 0) {
		printf("error: listen: %d\n", errno);
		exit(1);
	}

	printf("Single-threaded TCP echo server waits for a connection on "
	       "port %d...\n", BIND_PORT);

	while (1) {
        struct sockaddr_in client_addr;

		socklen_t client_addr_len = sizeof(client_addr);
		char addr_str[32];
		int client = accept(serv, (struct sockaddr *)&client_addr,
				    &client_addr_len);

		if (client < 0) {
			printf("error: accept: %d\n", errno);
			continue;
		}

		inet_ntop(client_addr.sin_family, &client_addr.sin_addr,
			  addr_str, sizeof(addr_str));
		printf("Connection #%d from %s\n", counter++, addr_str);

		while (1) {
			char buf[128], *p;
			int len = recv(client, buf, sizeof(buf), 0);
			int out_len;

			if (len <= 0) {
				if (len < 0) {
					printf("error: recv: %d\n", errno);
				}
				break;
			}

			p = buf;
			do {
				out_len = send(client, p, len, 0);
				if (out_len < 0) {
					printf("error: send: %d\n", errno);
					goto error;
				}
				p += out_len;
				len -= out_len;
			} while (len);
		}

error:
		close(client);
		printf("Connection from %s closed\n", addr_str);
	}
	return 0;
}
