/*
  XMotion Mega motor bridge

  Board in Arduino IDE: Arduino Leonardo (ATmega32U4).
  Flash this to XMotion through its own Micro-USB port.

  Wiring from ESP32-S3 to XMotion:
    ESP GPIO43 TX --[3.3V -> 5V UART level shifter]--> XMotion D0 / RX
    ESP GND ------------------------------------------> XMotion GND

  Do NOT connect XMotion D1/TX to the ESP32 unless a 5V -> 3.3V level shifter
  is fitted. This bridge does not need a return UART line.

  The board silk-screen in the supplied photos identifies:
    Left motor:  D9 PWM, D5 DIR
    Right motor: D10 PWM, D13 DIR

  Packet from ESP32: A5, left int16 little-endian, right int16 little-endian,
  XOR checksum. Range is -1000..1000. Invalid or stale packets stop motors.
*/

#include <Arduino.h>

constexpr uint8_t LEFT_PWM = 9, LEFT_DIR = 5;
constexpr uint8_t RIGHT_PWM = 10, RIGHT_DIR = 13;
constexpr bool LEFT_INVERTED = false;   // Change only after wheels-up testing.
constexpr bool RIGHT_INVERTED = false;  // Change only after wheels-up testing.
constexpr uint32_t COMMAND_TIMEOUT_MS = 80;

uint32_t lastPacketMs = 0;
uint8_t packet[6];
uint8_t packetIndex = 0;

void setMotor(uint8_t pwmPin, uint8_t dirPin, int16_t command, bool inverted) {
  command = constrain(command, -1000, 1000);
  if (inverted) command = -command;
  digitalWrite(dirPin, command >= 0 ? HIGH : LOW);
  analogWrite(pwmPin, map(abs(command), 0, 1000, 0, 255));
}

void stopMotors() {
  analogWrite(LEFT_PWM, 0);
  analogWrite(RIGHT_PWM, 0);
}

void acceptPacket() {
  const uint8_t checksum = packet[0] ^ packet[1] ^ packet[2] ^ packet[3] ^ packet[4];
  if (packet[0] != 0xA5 || packet[5] != checksum) return;
  const int16_t left = static_cast<int16_t>(packet[1] | (packet[2] << 8));
  const int16_t right = static_cast<int16_t>(packet[3] | (packet[4] << 8));
  setMotor(LEFT_PWM, LEFT_DIR, left, LEFT_INVERTED);
  setMotor(RIGHT_PWM, RIGHT_DIR, right, RIGHT_INVERTED);
  lastPacketMs = millis();
}

void readPackets() {
  while (Serial1.available()) {
    const uint8_t value = Serial1.read();
    if (packetIndex == 0 && value != 0xA5) continue;
    packet[packetIndex++] = value;
    if (packetIndex == sizeof(packet)) {
      acceptPacket();
      packetIndex = 0;
    }
  }
}

void setup() {
  pinMode(LEFT_PWM, OUTPUT); pinMode(LEFT_DIR, OUTPUT);
  pinMode(RIGHT_PWM, OUTPUT); pinMode(RIGHT_DIR, OUTPUT);
  stopMotors();
  Serial1.begin(115200); // D0/RX from ESP32, D1/TX intentionally unused.
  Serial.begin(115200);  // Optional USB debug only.
  Serial.println("XMotion bridge ready; motors stop after 80 ms without a valid ESP packet.");
}

void loop() {
  readPackets();
  if (millis() - lastPacketMs > COMMAND_TIMEOUT_MS) stopMotors();
}
