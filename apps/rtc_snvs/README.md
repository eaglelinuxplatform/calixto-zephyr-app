# SNVS RTC Shell Test Application

## Description
Tests the i.MX RT1176 **Secure Non-Volatile Storage (SNVS) RTC** using Zephyr shell commands. The application supports setting and reading the current date and time, configuring a one-shot alarm, and cancelling a pending alarm. Date and time are handled in **UTC**.

## Hardware Connection
- Uses the i.MX RT1176's internal SNVS RTC.
- No external RTC module is required for this test.

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Build and Flash
Build the application from the workspace root:

```bash
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

Flash the application:

```bash
west flash
```

## Usage

Open the serial terminal to access the Zephyr shell.

**Set the RTC date and time (UTC):**

```text
rtc set <year> <month> <day> <hour> <minute> <second>
```

Example:

```text
rtc set 2026 10 28 11 30 0
```

**Read the current date and time:**

```text
rtc get
```

**Set a one-shot alarm** for a specified number of seconds from now:

```text
rtc alarm <seconds>
```

Example:

```text
rtc alarm 60
```

**Cancel a pending alarm:**

```text
rtc cancel
```

## Expected Result
At startup, the console displays:

```text
=== SNVS RTC Shell Test ===
SNVS counter is ready
Use 'rtc set', 'rtc get', 'rtc alarm', 'rtc cancel' in the shell.
```

The `rtc get` command displays the current date, time, timezone, and weekday. When an alarm expires, the application prints an alarm-triggered message with the current UTC date and time.
