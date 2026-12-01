# PCF8563 RTC Test Application

## Description
Tests the **PCF8563 Real-Time Clock (RTC)** using Zephyr shell commands to set and read the date and time. The application validates the entered date and time and calculates the weekday automatically.

## Hardware Connection
- The PCF8563 RTC is connected through **LPI2C5** on the Calixto i.MX RT1176 board.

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

Connect to the board through a serial terminal to access the Zephyr shell.

**Set the RTC date and time:**

```text
rtc set <year> <month> <day> <hour> <minute> <second>
```

Example:

```text
rtc set 2026 10 9 11 30 0
```

**Read the current RTC date and time:**

```text
rtc get
```

The RTC returns the current date and time based on the configured value.
