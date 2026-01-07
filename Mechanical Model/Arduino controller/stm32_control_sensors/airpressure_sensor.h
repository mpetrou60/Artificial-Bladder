#ifndef AIRPRESSURE_SENSOR_H
#define AIRPRESSURE_SENSOR_H

#include <Arduino.h>

void initAirpressureSensor(int pin);
float readAirPressure();

#endif
