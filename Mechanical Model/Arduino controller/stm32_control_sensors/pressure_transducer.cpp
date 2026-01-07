#include "pressure_transducer.h"

TwoWire Wire2(D14, D15); // D14 = SDA, D15 = SCL
NAU7802 myScale; //Create instance of the NAU7802 class

void initPressureTransducer() {
    Wire2.begin();

    while (myScale.begin() == false) {
      Serial.println("Detecting pressure sensor...");
//      while (1);
    }
    Serial.println("Scale detected!");
}

float readLiquidPressure() {
    if(myScale.available() == true) {
      int32_t currentReading = myScale.getReading();
      float pressure = currentReading;  // Adjust scaling * (0.25/16389)
      return pressure;
    }    
    return -1.0;
}
