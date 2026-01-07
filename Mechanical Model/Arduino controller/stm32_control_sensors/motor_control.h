#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <Arduino.h>

void initMotorControl(int pwmPin);
void setPumpSpeed(float flowRate);

#endif
