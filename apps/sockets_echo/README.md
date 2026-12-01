# Ethernet Socket Echo

## Description
Demonstrates a TCP echo server using the Zephyr BSD Sockets API. The server listens on TCP port **4242** and echoes received data back to the connected client.

The application supports two Ethernet controllers:
- **ENET** using `enet.overlay`
- **ENET1G** using `enet1g.overlay`

There is no default Ethernet controller. Select exactly one overlay for each build.

## Hardware Requirements
- Calixto i.MX RT1176 board
- Ethernet cable
- Host PC with an Ethernet interface
- Network connection between the board and PC

## UART Connection
- Connect J4 connector signals to the Serial Converter UART interface.
- Open Tera Term on the PC.
- Select the appropriate serial port.
- Set the Speed to **115200**.
- Set the Data to **8-bit**.
- Set the Parity to **None**.
- Set the Stop bits to **1-bit**.

## Network Configuration

The application uses static IPv4 configuration:

| Device | IP address |
|---|---|
| i.MX RT1176 board | `192.168.1.10` |
| Host PC | `192.168.1.15` |
| Subnet mask (typical) | `255.255.255.0` |
| TCP server port | `4242` |

The board address and peer address are configured in `prj.conf`:

```ini
CONFIG_NET_CONFIG_MY_IPV4_ADDR="192.168.1.10"
CONFIG_NET_CONFIG_PEER_IPV4_ADDR="192.168.1.15"
```

Configure the PC's Ethernet interface with the specified IP address and a compatible subnet mask. Ensure the selected Ethernet interface and PHY are connected correctly.

## Build and Flash

Run these commands from the workspace root.

### Using ENET

```bash
west build -p always -b imxrt1176_som/mimxrt1176/cm7 .\calixto-zephyr-app\apps\sockets_echo -- -DEXTRA_DTC_OVERLAY_FILE="enet.overlay"
west flash
```

### Using ENET1G

```bash
west build -p always -b imxrt1176_som/mimxrt1176/cm7 .\calixto-zephyr-app\apps\sockets_echo -- -DEXTRA_DTC_OVERLAY_FILE="enet1g.overlay"
west flash
```

Use a pristine build when switching between Ethernet controllers to ensure the previous Device Tree configuration is removed.

## Testing the Echo Server

From the host PC, connect to the board using TCP port `4242`.

Using Telnet:

```bash
telnet 192.168.1.10 4242
```

Or using Netcat:

```bash
nc 192.168.1.10 4242
```

Type a message after the connection is established:

```text
Hello
```

The server should echo the received text:

```text
Hello
```

## Troubleshooting
- Verify that the board and PC use the configured IP addresses.
- Ensure both devices use compatible subnet masks and are connected to the same network.
- Check the Ethernet link and the selected controller's PHY configuration.
- Confirm that the application is listening on TCP port `4242`.
- If switching between ENET and ENET1G, rebuild using the appropriate overlay and a pristine build.

## Quick Reference

| Action | Value |
|---|---|
| Board IP | `192.168.1.10` |
| PC IP | `192.168.1.15` |
| TCP port | `4242` |
| ENET overlay | `enet.overlay` |
| ENET1G overlay | `enet1g.overlay` |
