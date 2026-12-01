# PWM Test Sample

## Description
Generates a **5 kHz PWM signal** using FlexPWM1 PWM2 Channel 0. The duty cycle increases from **0% to 100% in steps of 10%**, with a one-second delay between each step. The cycle repeats continuously.

## Hardware Connection
- Connect the **FlexPWM1 PWM2 CH0** signal to the LED at **J9 pin 19**.

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Build
```bash
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## Expected Result
The UART console displays the PWM frequency, duty cycle, period, and pulse width.

Example output:
```text
================================
 PWM Test
 Frequency: 5000 Hz
================================
PWM: Frequency=5000 Hz, Duty=0%, Period=200000 ns, Pulse=0 ns
PWM: Frequency=5000 Hz, Duty=10%, Period=200000 ns, Pulse=20000 ns
PWM: Frequency=5000 Hz, Duty=20%, Period=200000 ns, Pulse=40000 ns
...
PWM: Frequency=5000 Hz, Duty=100%, Period=200000 ns, Pulse=200000 ns
```

The LED brightness should change as the duty cycle increases, provided the LED circuit supports PWM dimming.
