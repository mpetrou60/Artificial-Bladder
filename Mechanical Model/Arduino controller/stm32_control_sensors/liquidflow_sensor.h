#ifndef LIQUIDFLOW_SENSOR_H
#define LIQUIDFLOW_SENSOR_H

#include <Wire.h>

unsigned long initLiquidFlowSensor();
void startMeasurement();
void stopMeasurement();
float readLiquidflow();
float getLiquidVolume(float flowRate, unsigned long &lastUpdateTime);

#endif
