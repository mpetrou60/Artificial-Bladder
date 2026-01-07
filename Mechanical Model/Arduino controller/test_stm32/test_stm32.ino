// Set up Qwiic Scale - default address 0x2A
#include <Wire.h>
#include "SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h"

NAU7802 myScale; //Create instance of the NAU7802 class

// Set up Sensirion SLF3S-4000B - default address 0x08
#include <Arduino.h>
#include <SensirionI2cSf06Lf.h>

TwoWire Wire2(PB11, PB10);  // SDA, SCL

SensirionI2cSf06Lf sensor;

static char errorMessage[64];
static int16_t error;

// Define pins
#define SWITCH_PIN D8
#define PUMP_PIN D4
#define MCKIBBEN_VALVE_PIN D7
#define URETHRA_VALVE_PIN D10
#define AIRFLOW_PIN A0

// Define parameters for air Flow transmitter: SFTE-5U-M5F-B-2.5K
const float voltageMin = 1.0; // Minimum sensor output voltage (V)
const float voltageMax = 5.0; // Maximum sensor output voltage (V)
const float flowMin = 0.0;    // Minimum flow rate (L/min)
const float flowMax = 5.0;    // Maximum flow rate (L/min)

void print_byte_array(uint8_t* array, uint16_t len) {
  uint16_t i = 0;
  Serial.print("0x");
  for (; i < len; i++) {
    Serial.print(array[i], HEX);
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(100);
  }
  Serial.println("Test 1");

  // initialise input ports
  pinMode(USER_BTN, INPUT_PULLUP);

  pinMode(PUMP_PIN, OUTPUT);
  pinMode(MCKIBBEN_VALVE_PIN, OUTPUT);
  pinMode(URETHRA_VALVE_PIN, OUTPUT);

  pinMode(LED_BUILTIN, OUTPUT);

  Wire.begin();      // for Qwiic Scale (I2C1)
  Wire2.begin();     // for Sensirion (I2C2)
//  Wire2.setClock(100000); // or try 400000

  // Sensirion SLF3S-4000B
  sensor.begin(Wire2, SLF3C_1300F_I2C_ADDR_08);

  sensor.stopContinuousMeasurement();
  delay(100);
  uint32_t productIdentifier = 0;
  uint8_t serialNumber[8] = {0};
  error = sensor.readProductIdentifier(productIdentifier, serialNumber, 8);
  if (error != NO_ERROR) {
    Serial.print("Error trying to execute readProductIdentifier(): ");
    errorToString(error, errorMessage, sizeof errorMessage);
    Serial.println(errorMessage);
//    return;
  }

  Serial.print("productIdentifier: ");
  Serial.print(productIdentifier);
  Serial.print("\t");
  Serial.print("serialNumber: ");
  print_byte_array(serialNumber, 0);
  Serial.println();
  error = sensor.startH2oContinuousMeasurement();
  if (error != NO_ERROR) {
    Serial.print("Error trying to execute startH2oContinuousMeasurement(): ");
    errorToString(error, errorMessage, sizeof errorMessage);
    Serial.println(errorMessage);
//    return;
  }

  // Qwiic scale
    while (myScale.begin() == false) {
      Serial.println("Scale not detected. Please check wiring. Freezing...");
      delay(500);
//      while(1);
    }
    Serial.println("Scale detected!");
}

void loop() {
  // put your main code here, to run repeatedly:

  int button_state = digitalRead(USER_BTN);
  int switch_state = digitalRead(SWITCH_PIN);

//  // air Flow transmitter: SFTE-5U-M5F-B-2.5K
//  int analogValue = analogRead(AIRFLOW_PIN);
//  float voltage = analogValue * (5.0 / 1023.0); // Convert analog reading to voltage
//  float flowRate = ((voltage - voltageMin) / (voltageMax - voltageMin)) * (flowMax - flowMin) + flowMin;
//
//  // Ensure flow rate is within expected bounds
//  flowRate = constrain(flowRate, flowMin, flowMax);
//
//  Serial.print("Flow Rate: ");
//  Serial.print(flowRate);
//  Serial.print(", Analog Rate: ");
//  Serial.print(analogValue);
//  Serial.println(" L/min");
//
//  delay(500); // Wait half a second before next reading
//  
//  // Sensirion SLF3S-4000B
//  float aFlow = 0.0;
//  float aTemperature = 0.0;
//  uint16_t aSignalingFlags = 0;
//  delay(200);
//  error = sensor.readMeasurementData(INV_FLOW_SCALE_FACTORS_SLF3C_1300F, aFlow, aTemperature, aSignalingFlags);
////  if (error != NO_ERROR) {
////    Serial.print("Error trying to execute readMeasurementData(): ");
////    errorToString(error, errorMessage, sizeof errorMessage);
////    Serial.println(errorMessage);
////    return;
////  }
//
//  Serial.print("aFlow: ");
//  Serial.print(aFlow);
//  Serial.print("\t");
//  Serial.print("aTemperature: ");
//  Serial.print(aTemperature);
//  Serial.print("\t");
//  Serial.print("aSignalingFlags: ");
//  Serial.print(aSignalingFlags);
//  Serial.print("\t");
//  
//  // Qwiic Scale
//  if (myScale.available() == true) {
//    int32_t currentReading = myScale.getReading();
//    Serial.print("Detrusor Pressure: ");
//    Serial.println(currentReading);
//  }

  if (button_state == LOW) {
//    digitalWrite(LED_BUILTIN, HIGH);  // Turn LED on
//    digitalWrite(URETHRA_VALVE_PIN, HIGH);   
//    delay(500);
//    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
//    digitalWrite(URETHRA_VALVE_PIN, LOW);   
//    delay(500);

    digitalWrite(MCKIBBEN_VALVE_PIN, HIGH);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off   
    Serial.println("AIR IN");
    delay(5000);
    digitalWrite(MCKIBBEN_VALVE_PIN, LOW);   
    Serial.println("AIR OUT");
    delay(5000);
  }

  if (switch_state == LOW) {
    digitalWrite(PUMP_PIN, HIGH);
    Serial.println("PUMP ON");
  }
  else {
    digitalWrite(PUMP_PIN, LOW);
    Serial.println("PUMP OFF");

    
  }
}
