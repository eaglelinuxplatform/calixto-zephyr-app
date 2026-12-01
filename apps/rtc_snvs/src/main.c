/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/counter.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/timeutil.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define TIMER            DT_NODELABEL(snvs_rtc)
#define ALARM_CHANNEL_ID 0

int mcux_snvs_rtc_set(const struct device *dev, uint32_t ticks);

static const struct device *const counter_dev = DEVICE_DT_GET(TIMER);
static struct counter_alarm_cfg alarm_cfg;

static const char *const wday_names[] = {
	"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};

static void format_datetime(char *buf, size_t len, uint32_t epoch)
{
	time_t t = epoch;
	struct tm tm;

	gmtime_r(&t, &tm);
	snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d UTC (%s)",
		 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
		 tm.tm_hour, tm.tm_min, tm.tm_sec, wday_names[tm.tm_wday]);
}

/* Runs in ISR context: printk only, no shell calls. */
static void alarm_cb(const struct device *dev, uint8_t chan_id,
		     uint32_t ticks, void *user_data)
{
	char buf[48];
	uint32_t now;

	ARG_UNUSED(chan_id);
	ARG_UNUSED(ticks);
	ARG_UNUSED(user_data);

	if (counter_get_value(dev, &now) != 0) {
		printk("\n!!! Alarm triggered !!!\n");
		return;
	}

	format_datetime(buf, sizeof(buf), now);
	printk("\n!!! Alarm triggered !!! %s\n", buf);
}

static int parse_long(const struct shell *sh, const char *s, long *out)
{
	char *end;

	errno = 0;
	*out = strtol(s, &end, 10);

	if (errno == ERANGE || end == s || *end != '\0') {
		shell_error(sh, "Invalid numeric argument: %s", s);
		return -EINVAL;
	}

	return 0;
}

static int check_ready(const struct shell *sh)
{
	if (!device_is_ready(counter_dev)) {
		shell_error(sh, "SNVS counter device is not ready");
		return -ENODEV;
	}

	return 0;
}

/* rtc set <year> <month> <day> <hour> <minute> <second> */
static int cmd_rtc_set(const struct shell *sh, size_t argc, char **argv)
{
	static const int days_in_month[] = {
		31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
	};
	long v[6];
	int ret;

	ARG_UNUSED(argc);

	ret = check_ready(sh);
	if (ret != 0) {
		return ret;
	}

	for (int i = 0; i < 6; i++) {
		ret = parse_long(sh, argv[i + 1], &v[i]);
		if (ret != 0) {
			return ret;
		}
	}

	long year = v[0], month = v[1], day = v[2];
	long hour = v[3], minute = v[4], second = v[5];

	if (year < 2000 || year > 2099 || month < 1 || month > 12 ||
	    day < 1 || day > 31 || hour < 0 || hour > 23 ||
	    minute < 0 || minute > 59 || second < 0 || second > 59) {
		shell_error(sh, "Date/time value out of range");
		return -EINVAL;
	}

	int max_day = days_in_month[month - 1];

	if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) {
		max_day = 29;
	}

	if (day > max_day) {
		shell_error(sh, "Invalid day for the selected month");
		return -EINVAL;
	}

	struct tm tm = {
		.tm_year = (int)year - 1900,
		.tm_mon  = (int)month - 1,
		.tm_mday = (int)day,
		.tm_hour = (int)hour,
		.tm_min  = (int)minute,
		.tm_sec  = (int)second,
	};
	time_t epoch = timeutil_timegm(&tm);

	if (epoch < 0) {
		shell_error(sh, "Cannot convert date/time");
		return -EINVAL;
	}

	/* The alarm is stored as an absolute value, so changing the time
	 * under a pending alarm would make it fire at the wrong moment.
	 */
	if (counter_cancel_channel_alarm(counter_dev, ALARM_CHANNEL_ID) == 0) {
		shell_warn(sh, "Pending alarm cancelled (time changed)");
	}

	ret = mcux_snvs_rtc_set(counter_dev, (uint32_t)epoch);
	if (ret < 0) {
		shell_error(sh, "Failed to set RTC: %d", ret);
		return ret;
	}

	shell_print(sh, "RTC time set successfully");
	return 0;
}

/* rtc get */
static int cmd_rtc_get(const struct shell *sh, size_t argc, char **argv)
{
	char buf[48];
	uint32_t now;
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	ret = check_ready(sh);
	if (ret != 0) {
		return ret;
	}

	ret = counter_get_value(counter_dev, &now);
	if (ret != 0) {
		shell_error(sh, "Cannot read RTC: %d", ret);
		return ret;
	}

	format_datetime(buf, sizeof(buf), now);
	shell_print(sh, "RTC: %s", buf);
	return 0;
}

/* rtc alarm <seconds> */
static int cmd_rtc_alarm(const struct shell *sh, size_t argc, char **argv)
{
	long secs;
	int ret;

	ARG_UNUSED(argc);

	ret = check_ready(sh);
	if (ret != 0) {
		return ret;
	}

	ret = parse_long(sh, argv[1], &secs);
	if (ret != 0) {
		return ret;
	}

	if (secs < 1 || secs > 86400L * 365) {
		shell_error(sh, "Seconds must be 1..31536000");
		return -EINVAL;
	}

	/* The driver returns -EBUSY if a callback is still registered. */
	(void)counter_cancel_channel_alarm(counter_dev, ALARM_CHANNEL_ID);

	alarm_cfg.flags = 0;
	alarm_cfg.ticks = counter_us_to_ticks(counter_dev, (uint64_t)secs * USEC_PER_SEC);
	alarm_cfg.callback = alarm_cb;
	alarm_cfg.user_data = NULL;

	ret = counter_set_channel_alarm(counter_dev, ALARM_CHANNEL_ID, &alarm_cfg);
	if (ret != 0) {
		shell_error(sh, "Failed to set alarm: %d", ret);
		return ret;
	}

	shell_print(sh, "Alarm set for %ld second(s) from now", secs);
	return 0;
}

/* rtc cancel */
static int cmd_rtc_cancel(const struct shell *sh, size_t argc, char **argv)
{
	int ret;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	ret = check_ready(sh);
	if (ret != 0) {
		return ret;
	}

	ret = counter_cancel_channel_alarm(counter_dev, ALARM_CHANNEL_ID);
	if (ret != 0) {
		shell_error(sh, "Failed to cancel alarm: %d", ret);
		return ret;
	}

	shell_print(sh, "Alarm cancelled");
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(
	rtc_commands,
	SHELL_CMD_ARG(set, NULL,
		"Set RTC (UTC): <year> <month> <day> <hour> <minute> <second>",
		cmd_rtc_set, 7, 0),
	SHELL_CMD(get, NULL, "Read current RTC date and time", cmd_rtc_get),
	SHELL_CMD_ARG(alarm, NULL, "One-shot alarm: <seconds from now>",
		cmd_rtc_alarm, 2, 0),
	SHELL_CMD(cancel, NULL, "Cancel pending alarm", cmd_rtc_cancel),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(rtc, &rtc_commands, "SNVS RTC commands", NULL);

int main(void)
{
	printk("\n=== SNVS RTC Shell Test ===\n");

	if (!device_is_ready(counter_dev)) {
		printk("SNVS counter device is not ready\n");
		return 0;
	}

	printk("SNVS counter is ready\n");
	printk("Use 'rtc set', 'rtc get', 'rtc alarm', 'rtc cancel' in the shell.\n");

	return 0;
}