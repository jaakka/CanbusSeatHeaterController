# CAN Bus Seat Heater Controller

[Suomeksi](LUEMINUT.md)

This Arduino sketch controls the driver and passenger seat heaters over CAN. Each seat can be set independently to off, low, or high.

## Features

- High heat takes priority if both heat levels are requested for the same seat.
- Relay outputs start off. The controller switches off both seat heaters one second after the last valid control message.
- The controller sends a status message every 100 ms with relay output states, fault flags, supply voltage, and the voltage measured downstream of each heating element.
- The controller reports under- and overvoltage and flags low measured voltage on an active heater circuit. Voltage faults are reported in the status message. Automatic shutdown is triggered by the control message timeout.

## Hardware and setup

Use an Arduino-compatible board with a 10-bit ADC reading and a 1.1 V internal reference, plus an SPI-connected MCP2515 CAN module with an 8 MHz crystal. The CAN bus bitrate is 83.3 kbit/s.

| Pin | Function |
| --- | --- |
| D4 | Driver seat low heat relay control |
| D5 | Driver seat high heat relay control |
| D6 | Passenger seat low heat relay control |
| D7 | Passenger seat high heat relay control |
| D10 | MCP2515 SPI chip select (CS) |
| A0 | Supply voltage measurement |
| A1 | Voltage measurement downstream of the driver seat heating element |
| A2 | Voltage measurement downstream of the passenger seat heating element |

The relay outputs are active-low. The analog inputs measure voltage through voltage dividers. The sketch uses a scaling factor of `186.8 / 6.8` for A0 and `33.8 / 6.8` for A1 and A2.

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

| Byte | Contents |
| --- | --- |
| 0 | Relay output states in the same bit order as the control message. A value of 1 indicates an active output. |
| 1 | Fault flags |
| 2 | Supply voltage in 0.1 V increments |
| 3 | Voltage downstream of the driver seat heating element in 1 mV increments |
| 4 | Voltage downstream of the passenger seat heating element in 1 mV increments |

The maximum reportable values are 25.5 V for the supply and 255 mV for each seat measurement.

| Fault bit | Set when |
| --- | --- |
| 7 | Driver seat low heat is active and the measured seat voltage is below 15 mV |
| 6 | Driver seat high heat is active and the measured seat voltage is below 15 mV |
| 5 | Passenger seat high heat is active and the measured seat voltage is below 15 mV |
| 4 | Passenger seat low heat is active and the measured seat voltage is below 15 mV |
| 3 | The one-second control message timeout has elapsed |
| 2 | Supply voltage is below 10.5 V |
| 1 | Supply voltage is above 15.5 V |
| 0 | Unused |
