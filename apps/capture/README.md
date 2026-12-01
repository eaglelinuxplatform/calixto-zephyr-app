
# Camera and Display Sample

## Description
Captures video frames from the camera and displays them on the LCD. The application reports video capabilities, active format, frame size, and timestamp.

## Hardware Connections
- **J11:** Connect the MIPI DSI display.
- **J14:** Connect the MIPI CSI camera.
- Ensure the camera and display are properly connected before powering on the board.

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Configuration
- Camera interface: MIPI CSI
- Camera sensor: ov5640
- Display interface: MIPI DSI
- Display panel: Waveshare 4inch
- Video format: XRGB32
- Requested resolution: 640 × 480
- LCD resolution: 480 × 800

## Build
```bash
west build -b imxrt1176_som/mimxrt1176/cm7 .
```

## Expected Output
```text
Video device: ...
- Active format: ... 640x480 pitch 2560
Capture started
Got frame 0! size: ...; timestamp ... ms
```

*Note: Actual video format, frame size, and timestamps depend on the camera pipeline and driver configuration.*
