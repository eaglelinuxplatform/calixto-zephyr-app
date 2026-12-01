
# USB CDC ACM

## Description
Demonstrates USB CDC ACM functionality on the i.MX RT1176. The USB controller is selected using a Device Tree overlay.

## Supported Configurations

| Overlay | USB Controller | USB PHY |
|---|---|---|
| `usb1.overlay` | USB1 | USBPHY1 |
| `usb2.overlay` | USB2 | USBPHY2 |

**Important:** No USB controller is selected by default. Select only one overlay per build.

## Using USB1

```bash
west build -b imxrt1176_som/mimxrt1176/cm7 . -- -DEXTRA_DTC_OVERLAY_FILE="usb1.overlay"
west flash
```

Configuration: USB1 → USBPHY1 → Zephyr USB Device Controller → CDC ACM UART.

## Using USB2

```bash
west build -b imxrt1176_som/mimxrt1176/cm7 . -- -DEXTRA_DTC_OVERLAY_FILE="usb2.overlay"
west flash
```

Configuration: USB2 → USBPHY2 → Zephyr USB Device Controller → CDC ACM UART.

## Important Notes
- Select either `usb1.overlay` or `usb2.overlay`.
- Do not use both overlays in the same build.
- The selected controller becomes `zephyr_udc0`.
- The selected controller provides the CDC ACM UART interface.

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.
