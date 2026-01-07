#include "airpressure_sensor.h"

int pressureSensorPin;

void initAirpressureSensor(int pin) {
    pressureSensorPin = pin;
    pinMode(pressureSensorPin, INPUT);
}

float readAirPressure() {
    int rawValue = analogRead(pressureSensorPin);
    float voltage = rawValue * (3.3 / 4095.0);  // Adjust for your ADC resolution
    float pressure = voltage * (5.0 / 3.3);  // Adjust based on Festo SFTE specs
    return pressure;
}
