
# CAN Transmit/Receive Sample

## Description
Transmits and receives standard CAN frames using CAN ID `0x123` at 1 Mbps. A frame is transmitted every second, and received frames are printed to the console.

## Hardware Connection
- Connect the CAN interface through the **J7 connector**.
- Connect the CAN bus to a compatible CAN transceiver and another CAN node.
- Ensure proper CAN_H, CAN_L, and ground connections.
- Use appropriate bus termination (typically 120 Ω at each end).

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

## Expected Output
```text
CAN transmit/receive test started
CAN bitrate: 1 Mbps
CAN ID: 0x123
TX: ID=0x123 DLC=8 DATA=00 11 22 33 44 55 66 77
```

*Note: Received frames appear when matching CAN traffic is present on the bus. The CAN controller must have a compatible physical interface and bus configuration.*