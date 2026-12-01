
# GPIO Sample

## Description
Demonstrates GPIO input interrupts, GPIO output control, and LED toggling on the i.MX RT1176. The LED toggles every second, and falling-edge interrupts on GPIO inputs print messages to the console.

## Hardware Connections
- **J13 Pin 2:** GPIO input interrupt — GPIO2 pin 11.
- **J13 Pin 3:** GPIO input interrupt — GPIO2 pin 13.
- **J13 Pin 4:** GPIO input interrupt — GPIO2 pin 14.
- **J13 Pin 5:** GPIO output — GPIO8 pin 17.

## UART Connection
- Connect J4 debug connector to the MCU-Link Debug Probe UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the baud rate to **115200**.

## Build
```bash id="u6k0ej"
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## Expected Output
```text id="g7t0a2"
GPIO SAMPLE
INT: Port=..., Pin=11
INT: Port=..., Pin=13
INT: Port=..., Pin=14
```

*Note: Interrupt messages appear when the corresponding input pins experience falling edges. Ensure the external signals use compatible voltage levels.*
