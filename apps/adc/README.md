
# ADC Sample

## Description
Reads the ADC value from LPADC0 CH2 and displays the raw ADC value and voltage in millivolts every second.

## Hardware Connection
- Connect a 0–1.8 V input signal to **J9 pin 23 (LPADC0 CH2)**.
- Ensure the input voltage stays within the specified range.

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
ADC Test Application Started
Raw ADC value: 2048 | Voltage: 900 mV
Raw ADC value: 2100 | Voltage: 923 mV
```

*Note: Output values are examples; actual readings depend on the input voltage and ADC configuration.*
