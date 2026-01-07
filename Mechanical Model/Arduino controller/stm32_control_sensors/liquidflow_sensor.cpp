#include "liquidflow_sensor.h"

#define LIQUID_FLOW_SENSOR_ADDR 0x08  // Update based on SLF3S-4000B
#define START_MEASUREMENT_WATER 0x3608
#define STOP_MEASUREMENT 0x3FF9
#define SCALE_FACTOR_FLOW 58368

TwoWire Wire1(A4, A5); // A4 = SDA, A5 = SCL 

float totalVolume = 0.0; // Accumulated volume in ml
unsigned long lastUpdateTime = 0; // Time tracking for integration

unsigned long initLiquidFlowSensor() {
    Wire1.begin();
    startMeasurement();
    return lastUpdateTime = millis();
}

void startMeasurement() {
  Wire1.beginTransmission(LIQUID_FLOW_SENSOR_ADDR);
  Wire1.write(highByte(START_MEASUREMENT_WATER));
  Wire1.write(lowByte(START_MEASUREMENT_WATER));
  Wire1.endTransmission();
  delay(12); // Wait for first measurement
}

void stopMeasurement() {
  Wire1.beginTransmission(LIQUID_FLOW_SENSOR_ADDR);
  Wire1.write(highByte(STOP_MEASUREMENT));
  Wire1.write(lowByte(STOP_MEASUREMENT));
  Wire1.endTransmission();
}

float readLiquidflow() {
    Wire1.requestFrom(LIQUID_FLOW_SENSOR_ADDR, 2);
    if (Wire1.available() == 2) {
        uint16_t rawData = (Wire1.read() << 8) | Wire1.read();
        
        float rawFlow = rawData / SCALE_FACTOR_FLOW; // Convert to ml/min
        float flow = (int16_t)rawFlow;
        return flow;
    }
    return -1.0;
}

float getLiquidVolume(float flowRate, unsigned long &lastUpdateTime) {

  // Time-based volume calculation
  unsigned long currentTime = millis();
  float timeStep = (currentTime - lastUpdateTime) / 60000.0; // Convert ms to minutes
  lastUpdateTime = currentTime;

  totalVolume += flowRate * timeStep; // Volume = Flow Rate * Time

  return totalVolume;
}
