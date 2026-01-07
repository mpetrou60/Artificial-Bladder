#include <Wire.h>
#include "HX711.h" //This library can be obtained here http://librarymanager/All#Avia_HX711

// set up load cell amplifier for pressure transducer
#define calibration_factor 11280 // CHECK CALIBRATION PLEASE MARIA

#define LOADCELL_DOUT_PIN  3
#define LOADCELL_SCK_PIN  2

HX711 scale;

#define SLAVE_ADDRESS 8 // I2C address of Arduino 2

float mechPressure = 0.0;   // Measured pressure

void setup() {
  Wire.begin(8);                // Set up I2C with Arduino 2 as slave (address 8)
  Serial.begin(9600);

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale(calibration_factor); //This value is obtained by using the SparkFun_HX711_Calibration sketch
  scale.tare();  //Assuming there is no weight on the scale at start up, reset the scale to 0

}

void loop() {
  // Read pressure (P_B) from the transducer
  mechPressure = scale.get_units(); // Get output of pressure transducer

  // Send pressure and pelvic firing rate to Arduino 2
  Wire.beginTransmission(SLAVE_ADDRESS);
  Wire.write((byte*)&mechPressure, sizeof(mechPressure));
  Wire.endTransmission();

  delay(100); // Adjust delay as needed
}