#include <SPI.h>
#include <mcp2515.h>

#define PinDriverSeatLowHeat 6
#define PinDriverSeatHighHeat 7
#define PinPassengerSeatLowHeat 8
#define PinPassengerSeatHighHeat 9

#define DeviceInputPid 0x123
#define DeviceOutputPid 0x124

#define STATUS_INTERVAL_MS 100
#define MESSAGE_TIMEOUT_MS 1000

unsigned long last_status_message;

struct can_frame statusMsg;

unsigned long last_message;

struct can_frame canMsg;
MCP2515 CANB(10);

void setup() {
  Serial.begin(115200);
  SPI.begin();

  pinInit(PinDriverSeatLowHeat);
  pinInit(PinDriverSeatHighHeat);
  pinInit(PinPassengerSeatLowHeat);
  pinInit(PinPassengerSeatHighHeat);

  
  CANB.reset();

  if (CANB.setBitrate(CAN_83K3BPS, MCP_8MHZ) != MCP2515::ERROR_OK || CANB.setNormalMode() != MCP2515::ERROR_OK) {
      Serial.println("CAN initialization failed");
      while (true) {}
  }
  Serial.println("CAN ready");
}

void loop()
{
    if (CANB.readMessage(&canMsg) == MCP2515::ERROR_OK)
    {
        if (canMsg.can_id == DeviceInputPid && canMsg.can_dlc >= 1)
        {
            // Deny both relays
            bool driverSeatHigh = bitRead(canMsg.data[0], 6) == 1;
            bool driverSeatLow = (bitRead(canMsg.data[0], 7) == 1 && !driverSeatHigh);
            bool passengerSeatHigh = bitRead(canMsg.data[0], 5) == 1;
            bool passengerSeatLow = (bitRead(canMsg.data[0], 4) == 1 && !passengerSeatHigh);

            // Reversed with ! because relays is on with low.
            digitalWrite(PinDriverSeatLowHeat, !driverSeatLow);
            digitalWrite(PinDriverSeatHighHeat, !driverSeatHigh);
            digitalWrite(PinPassengerSeatLowHeat, !passengerSeatLow);
            digitalWrite(PinPassengerSeatHighHeat, !passengerSeatHigh);
            last_message = millis();
        }
    }
    if(millis() - last_message >= MESSAGE_TIMEOUT_MS)
    {
      digitalWrite(PinDriverSeatLowHeat, HIGH);
      digitalWrite(PinDriverSeatHighHeat, HIGH);
      digitalWrite(PinPassengerSeatLowHeat, HIGH);
      digitalWrite(PinPassengerSeatHighHeat, HIGH);
    }
    sendStatus();
}

void sendStatus() {
    if (millis() - last_status_message < STATUS_INTERVAL_MS)
        return;

    last_status_message = millis();

    statusMsg.can_id = DeviceOutputPid;
    statusMsg.can_dlc = 1;

    statusMsg.data[0] = 0;

    bitWrite(statusMsg.data[0], 7, !digitalRead(PinDriverSeatLowHeat));
    bitWrite(statusMsg.data[0], 6, !digitalRead(PinDriverSeatHighHeat));
    bitWrite(statusMsg.data[0], 5, !digitalRead(PinPassengerSeatHighHeat));
    bitWrite(statusMsg.data[0], 4, !digitalRead(PinPassengerSeatLowHeat));

    CANB.sendMessage(&statusMsg);
}

void pinInit(uint8_t pin) {
  digitalWrite(pin, HIGH);
  pinMode(pin, OUTPUT);
}
