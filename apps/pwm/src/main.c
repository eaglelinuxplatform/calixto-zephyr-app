/*
 * Copyright (c) 2026 Calixto Systems Pvt Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/sys/printk.h>

#define PWM_NODE DT_CHILD(DT_ALIAS(pwm_test), pwm_test_led)

#if !DT_NODE_EXISTS(PWM_NODE)
#error "pwm-test alias is missing from the devicetree"
#endif

static const struct pwm_dt_spec pwm =
    PWM_DT_SPEC_GET(PWM_NODE);

#define PWM_FREQUENCY_HZ  5000U
#define PWM_PERIOD_NS     (NSEC_PER_SEC / PWM_FREQUENCY_HZ)

int main(void)
{
    int ret;
    uint32_t duty_percent;
    uint32_t pulse_ns;

    printk("\n================================\n");
    printk(" PWM Test\n");
    printk(" Frequency: %u Hz\n", PWM_FREQUENCY_HZ);
    printk("================================\n");

    if (!pwm_is_ready_dt(&pwm)) {
        printk("ERROR: PWM device is not ready\n");
        return 0;
    }

    while (1) {
        for (duty_percent = 0U;
             duty_percent <= 100U;
             duty_percent += 10U) {

            pulse_ns =
                (PWM_PERIOD_NS * duty_percent) / 100U;

            ret = pwm_set_dt(&pwm,
                             PWM_PERIOD_NS,
                             pulse_ns);

            if (ret < 0) {
                printk("ERROR: PWM configuration failed: %d\n",
                       ret);
                return 0;
            }

            printk("PWM: Frequency=%u Hz, Duty=%u%%, "
                   "Period=%u ns, Pulse=%u ns\n",
                   PWM_FREQUENCY_HZ,
                   duty_percent,
                   PWM_PERIOD_NS,
                   pulse_ns);

            k_sleep(K_SECONDS(1));
        }
    }

    return 0;
}