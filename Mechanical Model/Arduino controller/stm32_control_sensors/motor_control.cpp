#include "motor_control.h"

int motorPin;

void initMotorControl(int pwmPin) {
    motorPin = pwmPin;
    pinMode(motorPin, OUTPUT);
}

void setPumpSpeed(float flowRate) {
    int dutyCycle = map(flowRate, 0, 100, 0, 255);
    analogWrite(motorPin, dutyCycle);
}
