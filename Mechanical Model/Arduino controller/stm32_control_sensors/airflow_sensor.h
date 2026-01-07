#ifndef AIRFLOW_SENSOR_H
#define AIRFLOW_SENSOR_H

#include <Arduino.h>

void initAirflowSensor(int pin);
float readAirflow();

#endif