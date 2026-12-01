
# I2C Master and Target Sample

## Description
Demonstrates I2C master-to-target communication using LPI2C2 as the master and LPI2C5 as the target. The master writes three bytes, reads them back, and verifies the received data every two seconds.

## Hardware Connections
Connect the following pins on the i.MX RT1176 board:

- **J13 Pin 2 (LPI2C2 SDA)** → **J13 Pin 7 (LPI2C5 SDA)**
- **J9 Pin 7 (LPI2C2 SCL)** → **J9 Pin 18 (LPI2C5 SCL)**
- Connect a common GND between the interfaces.
- Ensure appropriate I2C pull-up resistors are present on SDA and SCL.

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Build
```bash id="v4sq4z"
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## Expected Output
```text id="q3q4q8"
I2C Master + Target Dynamic Data Test
Master ready
Target registered at address 0x42

Master sending: 00 01 02
Master: write successful
Master received: 00 01 02
PASS: Data matches
```
