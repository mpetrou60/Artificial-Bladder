#ifndef MCKIBBEN_CONTROL_H
#define MCKIBBEN_CONTROL_H

#include <Arduino.h>

void initMcKibbenControl(int valvePin);
void controlMcKibben(float neural_pressure, float measured_pressure, float neural_pelvic, float measured_pelvic);

#endif
