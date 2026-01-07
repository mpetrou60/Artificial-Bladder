#include "airflow_sensor.h"

int airflowPin;

void initAirflowSensor(int pin) {
    airflowPin = pin;
    pinMode(airflowPin, INPUT);
}

float readAirflow() {
    int rawValue = analogRead(airflowPin);
    float voltage = rawValue * (3.3 / 4095.0);  // Assuming 12-bit ADC, change for 10-bit (1023)
    float pressure = (voltage - 0.5) * (0.25 / 2.5);  // Adjust scaling based on sensor datasheet
    return pressure;
}
