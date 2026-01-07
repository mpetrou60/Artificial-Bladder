#include "mckibben_control.h"

int valvePin;

void initMcKibbenControl(int pin) {
    valvePin = pin;
    pinMode(valvePin, OUTPUT);
}

void controlMcKibben(float neural_pressure, float measured_pressure, float neural_pelvic, float measured_pelvic) {
    if ((neural_pressure > measured_pressure) | (neural_pelvic > measured_pelvic)) {
        digitalWrite(valvePin, HIGH);
    } else {
        digitalWrite(valvePin, LOW);
    }
}
