/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/rtc.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/util.h>
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

LOG_MODULE_REGISTER(rtc_ext, LOG_LEVEL_INF);

static const struct device *const rtc =
    DEVICE_DT_GET(DT_CHOSEN(zephyr_rtc));

static int get_weekday(int year, int month, int day)
{
    static const int offsets[] = {
        0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4
    };

    if (month < 3) {
        year--;
    }

    return (year + year / 4 - year / 100 + year / 400 +
            offsets[month - 1] + day) % 7;
}

static int get_date_time(const struct device *rtc_dev)
{
    struct rtc_time tm;

    int ret = rtc_get_time(rtc_dev, &tm);
    if (ret < 0) {
        printk("Cannot read date/time: %d\n", ret);
        return ret;
    }

    printk("RTC: %04d-%02d-%02d %02d:%02d:%02d (Weekday: %d)\n",
           tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
           tm.tm_hour, tm.tm_min, tm.tm_sec, tm.tm_wday);

    return 0;
}

/* rtc set <year> <month> <day> <hour> <minute> <second> */
static int cmd_rtc_set(const struct shell *sh,
                       size_t argc, char **argv)
{
    ARG_UNUSED(argc);

    if (!device_is_ready(rtc)) {
        shell_error(sh, "RTC device is not ready");
        return -ENODEV;
    }

    long year, month, day, hour, minute, second;
    char *end;

    long *values[] = {
        &year, &month, &day, &hour, &minute, &second
    };

    for (int i = 0; i < 6; i++) {
        errno = 0;
        *values[i] = strtol(argv[i + 1], &end, 10);

        if (errno == ERANGE || end == argv[i + 2] ||
            *end != '\0') {
            shell_error(sh, "Invalid numeric argument: %s",
                        argv[i + 1]);
            return -EINVAL;
        }
    }

    if (year < 2000 || year > 2099 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31 ||
        hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 ||
        second < 0 || second > 59) {
        shell_error(sh, "Date/time value out of range");
        return -EINVAL;
    }

    /* Validate month-specific day limits and leap years. */
    static const int days_in_month[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    int max_day = days_in_month[month - 1];

    if (month == 2 &&
        ((year % 4 == 0 && year % 100 != 0) ||
         year % 400 == 0)) {
        max_day = 29;
    }

    if (day > max_day) {
        shell_error(sh, "Invalid day for the selected month");
        return -EINVAL;
    }

    struct rtc_time tm = {
        .tm_year = (int)year - 1900,
        .tm_mon = (int)month - 1,
        .tm_mday = (int)day,
        .tm_hour = (int)hour,
        .tm_min = (int)minute,
        .tm_sec = (int)second,
        .tm_wday = get_weekday((int)year, (int)month, (int)day),
    };

    int ret = rtc_set_time(rtc, &tm);

    if (ret < 0) {
        shell_error(sh, "Failed to set RTC: %d", ret);
        return ret;
    }

    shell_print(sh, "RTC time set successfully");
    return get_date_time(rtc);
}

/* rtc get */
static int cmd_rtc_get(const struct shell *sh,
                       size_t argc, char **argv)
{
    ARG_UNUSED(argc);
    ARG_UNUSED(argv);

    if (!device_is_ready(rtc)) {
        shell_error(sh, "RTC device is not ready");
        return -ENODEV;
    }

    return get_date_time(rtc);
}

SHELL_STATIC_SUBCMD_SET_CREATE(
    rtc_commands,
    SHELL_CMD_ARG(set, NULL,
        "Set RTC: <year> <month> <day> <hour> <minute> <second>",
        cmd_rtc_set, 6, 6),
    SHELL_CMD(get, NULL, "Read current RTC date and time",
        cmd_rtc_get),
    SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(rtc, &rtc_commands, "RTC commands", NULL);

int main(void)
{
    printk("\n=== PCF8563 RTC Shell Test ===\n");

    if (!device_is_ready(rtc)) {
        printk("RTC device is not ready\n");
        return 0;
    }

    printk("RTC device is ready\n");
    printk("Use 'rtc set' or 'rtc get' in the shell.\n");

    return 0;
}