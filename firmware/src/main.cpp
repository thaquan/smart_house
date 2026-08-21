#include <Arduino.h>
#include <DHTesp.h>
#include <ESP32Servo.h>

namespace {
constexpr uint8_t DHT_PIN = 15;
constexpr uint8_t SERVO_PIN = 18;
constexpr uint8_t FAN_PIN = 5;
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BUZZER_PIN = 16;

constexpr float COOLING_ON_C = 30.0F;
constexpr float COOLING_OFF_C = 27.0F;
constexpr float ALARM_C = 35.0F;

DHTesp dht;
Servo ventServo;
bool cooling = false;

void setCooling(bool enabled) {
    cooling = enabled;
    digitalWrite(FAN_PIN, enabled ? HIGH : LOW);
    ventServo.write(enabled ? 90 : 0);
}

void setAlarm(bool enabled) {
    digitalWrite(LED_PIN, enabled ? HIGH : LOW);
    if (enabled) {
        tone(BUZZER_PIN, 1200);
    } else {
        noTone(BUZZER_PIN);
    }
}

void selfTest() {
    Serial.println("[SELF-TEST] Servo open, fan on, alarm on");
    setCooling(true);
    setAlarm(true);
    delay(1500);

    Serial.println("[SELF-TEST] All outputs off");
    setAlarm(false);
    setCooling(false);
    delay(500);
}
}  // namespace

void setup() {
    Serial.begin(115200);
    pinMode(FAN_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    dht.setup(DHT_PIN, DHTesp::DHT22);
    ventServo.setPeriodHertz(50);
    ventServo.attach(SERVO_PIN, 500, 2400);

    Serial.println("Smart greenhouse starting...");
    selfTest();
}

void loop() {
    const TempAndHumidity reading = dht.getTempAndHumidity();

    if (isnan(reading.temperature) || isnan(reading.humidity)) {
        Serial.println("[ERROR] Cannot read DHT22");
        setAlarm(true);
        delay(2000);
        return;
    }

    if (!cooling && reading.temperature >= COOLING_ON_C) {
        setCooling(true);
    } else if (cooling && reading.temperature <= COOLING_OFF_C) {
        setCooling(false);
    }

    const bool dangerous = reading.temperature >= ALARM_C;
    setAlarm(dangerous);

    Serial.printf(
        "Temperature: %.1f C | Humidity: %.1f %% | Fan: %s | Vent: %s | Alarm: %s\n",
        reading.temperature,
        reading.humidity,
        cooling ? "ON" : "OFF",
        cooling ? "OPEN" : "CLOSED",
        dangerous ? "ON" : "OFF"
    );

    delay(2000);
}
