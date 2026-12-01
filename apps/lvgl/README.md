
# LVGL Display Sample

## Description
Displays the Calixto logo on the i.MX RT1176 LCD using LVGL at a resolution of **480 × 800**.

## Hardware Connection
- Connect the display to the **J11 MIPI DSI connector**.

## Configuration
- Display interface: MIPI DSI
- Display panel: Waveshare 4inch
- LCD resolution: 480 × 800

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
The Calixto logo is displayed on the LCD at **480 × 800** resolution.
