#include <SPI.h>
#include <mcp2515.h>

#define ERROR_DRIVER_LOW       7
#define ERROR_DRIVER_HIGH      6
#define ERROR_PASSENGER_HIGH   5
#define ERROR_PASSENGER_LOW    4
#define ERROR_COMMUNICATION    3
#define ERROR_UNDERVOLTAGE     2
#define ERROR_OVERVOLTAGE      1

#define PinDriverSeatLowHeat 4
#define PinDriverSeatHighHeat 5
#define PinPassengerSeatLowHeat 6
#define PinPassengerSeatHighHeat 7

#define PinRawPower A0
#define PinPowerAfterDriverSeatHeatElement A1
#define PinPowerAfterPassengerSeatHeatElement A2

#define DeviceInputPid 0x123
#define DeviceOutputPid 0x124

#define STATUS_INTERVAL_MS 100
#define MESSAGE_TIMEOUT_MS 1000

#define MIN_SEAT_VOLTAGE 0.015f // 15 mV

unsigned long last_status_message;

uint8_t errorFlags = 0;

struct can_frame statusMsg;

unsigned long last_message;

struct can_frame canMsg;
MCP2515 CANB(10);

void setup() {
  Serial.begin(115200);
  SPI.begin();

  analogReference(INTERNAL);

  pinInit(PinDriverSeatLowHeat);
  pinInit(PinDriverSeatHighHeat);
  pinInit(PinPassengerSeatLowHeat);
  pinInit(PinPassengerSeatHighHeat);

  pinMode(PinRawPower, INPUT);
  pinMode(PinPowerAfterDriverSeatHeatElement, INPUT);
  pinMode(PinPowerAfterPassengerSeatHeatElement, INPUT);
  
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
    handleErrors();
    sendStatus();
}

void sendStatus() {
    if (millis() - last_status_message < STATUS_INTERVAL_MS)
        return;

    last_status_message = millis();

    statusMsg.can_id = DeviceOutputPid;
    statusMsg.can_dlc = 5;

    statusMsg.data[0] = 0;

    bitWrite(statusMsg.data[0], 7, !digitalRead(PinDriverSeatLowHeat));
    bitWrite(statusMsg.data[0], 6, !digitalRead(PinDriverSeatHighHeat));
    bitWrite(statusMsg.data[0], 5, !digitalRead(PinPassengerSeatHighHeat));
    bitWrite(statusMsg.data[0], 4, !digitalRead(PinPassengerSeatLowHeat));

    statusMsg.data[1] = errorFlags;
    statusMsg.data[2] = static_cast<uint8_t>(constrain(getRawPowerVoltage() * 10.0f, 0.0f, 255.0f));
    statusMsg.data[3] = static_cast<uint8_t>(constrain(getDriverSeatVoltage() * 1000.0f, 0.0f, 255.0f));
    statusMsg.data[4] = static_cast<uint8_t>(constrain(getPassengerSeatVoltage() * 1000.0f, 0.0f, 255.0f));

    CANB.sendMessage(&statusMsg);
}

void pinInit(uint8_t pin) {
  digitalWrite(pin, HIGH);
  pinMode(pin, OUTPUT);
}

float getRawPowerVoltage() {
    return analogRead(PinRawPower) * (1.1f / 1023.0f) * (186.8f / 6.8f);
}

float getDriverSeatVoltage() {
    return analogRead(PinPowerAfterDriverSeatHeatElement) * (1.1f / 1023.0f) * (33.8f / 6.8f);
}

float getPassengerSeatVoltage() {
    return analogRead(PinPowerAfterPassengerSeatHeatElement) * (1.1f / 1023.0f) * (33.8f / 6.8f);
} 

void handleErrors()
{
    float voltage = getRawPowerVoltage();
    float driverVoltage = getDriverSeatVoltage();
    float passengerVoltage = getPassengerSeatVoltage();

    bitWrite(errorFlags, ERROR_COMMUNICATION, millis() - last_message >= MESSAGE_TIMEOUT_MS);
    bitWrite(errorFlags, ERROR_UNDERVOLTAGE, voltage < 10.5f);
    bitWrite(errorFlags, ERROR_OVERVOLTAGE, voltage > 15.5f);
    bitWrite(errorFlags, ERROR_DRIVER_LOW, !digitalRead(PinDriverSeatLowHeat) && driverVoltage < MIN_SEAT_VOLTAGE);
    bitWrite(errorFlags, ERROR_DRIVER_HIGH, !digitalRead(PinDriverSeatHighHeat) && driverVoltage < MIN_SEAT_VOLTAGE);
    bitWrite(errorFlags, ERROR_PASSENGER_LOW, !digitalRead(PinPassengerSeatLowHeat) && passengerVoltage < MIN_SEAT_VOLTAGE);
    bitWrite(errorFlags, ERROR_PASSENGER_HIGH, !digitalRead(PinPassengerSeatHighHeat) && passengerVoltage < MIN_SEAT_VOLTAGE);
}