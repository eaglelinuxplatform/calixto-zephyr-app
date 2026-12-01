
# Hello World

## Description
A basic Zephyr application that prints the board target.

## Build
```bash
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to 8-bit
- Set the Parity to None
- Set the Stop bits to 1-bit


## Expected Output
```text
Hello World! imxrt1176_som/mimxrt1176/cm7
```
