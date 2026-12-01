# LPUART8 Interrupt-Driven UART Test

## Description
Demonstrates interrupt-driven UART reception using **LPUART8**. The application receives incoming characters through UART interrupts and echoes each character back to the sender.

## Hardware Connection
LPUART8 is available on connector J9:

- **J9 pin 21:** UART RX
- **J9 pin 22:** UART TX

For testing with an external USB-to-UART adapter, connect:
- Board RX (J9 pin 21) to adapter TX.
- Board TX (J9 pin 22) to adapter RX.
- Board GND to adapter GND.

Use a compatible UART logic voltage level.

## UART Connection
- Connect the  Serial Converter to the J9 UART pins.
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Build
```bash id="5sp6er"
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## Expected Result
The UART console displays:

```text id="x8y1f6"
UART INTERRUPT TEST
Type characters to test interrupt-driven RX.
```

When characters are sent from the PC through the external serial adapter, the board echoes them back over LPUART8.