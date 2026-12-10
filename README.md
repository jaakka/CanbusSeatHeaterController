# CAN Bus Seat Heater Controller

[Suomeksi](LUEMINUT.md)

This Arduino sketch controls the driver and passenger seat heaters over CAN. Each seat can be set independently to off, low, or high.

## Features

- High heat takes priority if both heat levels are requested for the same seat.
- Relay outputs start off. The controller switches off both seat heaters one second after the last valid control message.
- The controller sends the relay output states every 100 ms.

## Hardware and setup

Use an Arduino-compatible board and an SPI-connected MCP2515 CAN module with an 8 MHz crystal. The CAN bus bitrate is 83.3 kbit/s.

| Pin | Function |
| --- | --- |
| D6 | Driver seat low heat relay control |
| D7 | Driver seat high heat relay control |
| D8 | Passenger seat low heat relay control |
| D9 | Passenger seat high heat relay control |
| D10 | MCP2515 SPI chip select (CS) |
| D11 | MCP2515 SPI MOSI (SI) |
| D12 | MCP2515 SPI MISO (SO) |
| D13 | MCP2515 SPI clock (SCK) |

On the classic Arduino Nano, use a 6-pin connector on D6–D11 and a 2-pin connector on adjacent ICSP pins 1 and 3. Identify pin 1 before fitting the connector. [Arduino Nano pinout](https://docs.arduino.cc/resources/pinouts/A000005-full-pinout.pdf)

- **Nano 6-pin connector, from D6 to D11.** D6 → IN1, D7 → IN2, D8 → IN3, D9 → IN4, D10 → MCP2515 CS, D11 → MCP2515 SI.
- **Nano 2-pin ICSP connector.** Pin 1 (D12) → MCP2515 SO, pin 3 (D13) → MCP2515 SCK.
- **Power.** Distribute regulated 5 V and common GND separately to the Nano, the 5 V relay board and the 5 V CAN module. Connect the Nano supply to its 5V pin.
- **CAN module.** Leave INT unconnected. Connect screw terminal H to CAN_H and L to CAN_L.

The relay outputs are active-low. To check the wiring with a separate test sketch, disconnect the heater loads and their 12 V feed. Activate D6–D9 one at a time and verify that IN1–IN4 respond in order.

1. Install the [arduino-mcp2515-83-333 library](https://github.com/jaakka/arduino-mcp2515-83-333) in the Arduino IDE.
2. Open [CanbusSeatHeaterController.ino](CanbusSeatHeaterController.ino), select the board and port, and upload the sketch.
3. Open the Serial Monitor at 115200 baud. The controller prints `CAN ready` after successful initialization. If initialization fails, it prints `CAN initialization failed` and halts.

## CAN messages

### Control message `0x123`

The message must contain at least one data byte. Bits 7–4 of the first byte select the requested heat levels. A value of 1 requests the corresponding level. Clearing both bits for a seat switches its heater off. Send the message at intervals shorter than one second to keep heating active.

| Bit | Heat request |
| --- | --- |
| 7 | Driver seat, low |
| 6 | Driver seat, high |
| 5 | Passenger seat, high |
| 4 | Passenger seat, low |

### Status message `0x124`

The message contains one data byte (DLC 1). Bits 7–4 follow the same layout as the control message. A set bit indicates an active Arduino relay output. Bits 3–0 are zero. The reported state is read from the Arduino output pins.
