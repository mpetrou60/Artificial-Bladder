// ---- QWIIC SCALE - BLADDER PRESSURE ----------------------------------------------

// Set up Qwiic Scale - default address 0x2A
#include <Wire.h>
#include "SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h"

NAU7802 myScale; //Create instance of the NAU7802 class

int32_t zeroOffset = -11624.0;
const int32_t calibrationFactor = 7706;

// ---- SENSIRION - WATER FLOW ------------------------------------------------------

// Set up Sensirion SLF3S-4000B - default address 0x08
// https://github.com/Sensirion/arduino-i2c-sf06-lf
#include <Arduino.h>
#include <SensirionI2cSf06Lf.h>

TwoWire Wire2(D3, D6);  // SDA, SCL

SensirionI2cSf06Lf sensor;

static char errorMessage[64];
static int16_t error;

// ---- DEFINE PINS -----------------------------------------------------------------

#define SWITCH_PIN D8
#define PUMP_PIN D4
#define MCKIBBEN_VALVE_PIN D7
#define URETHRA_VALVE_PIN D10
#define AIRFLOW_PIN A0

// ---- SENSIRION - AIR FLOW --------------------------------------------------------

// Define parameters for air Flow transmitter: SFTE-5U-M5F-B-2.5K
const float voltageMin = 1.0; // Minimum sensor output voltage (V)
const float voltageMax = 5.0; // Maximum sensor output voltage (V)
const float flowMin = 0.0;    // Minimum flow rate (L/min)
const float flowMax = 5.0;    // Maximum flow rate (L/min)

// --- PARAMETERS (MAYBE MOVE TO HEADER FILE TO CLEAN UP) ----------------------------

// Constants
const float volume_threshold = 200.0; // Maximum volume in mL
const unsigned long cough_duration = 5000; // Cough duration in milliseconds
const unsigned long contract_duration = 2000; // Contract detrusor duration in milliseconds
const unsigned long void_duration = 90000; // Voiding duration in milliseconds

// Variables
unsigned long last_cough_time = 0;
unsigned long last_time = 0;
unsigned long new_time = 0;
unsigned long time_diff = 0;

unsigned long void_start_time = 0;
unsigned long cough_start_time = 0;
unsigned long contract_start_time = 0;

unsigned long void_check_time = 0;
unsigned long cough_check_time = 0;
unsigned long contract_check_time = 0;

bool filling = false;
bool voiding = false;
bool void_check = false;
bool cough_check = false;
bool contract_check = false;

float new_volume = 0.0;
float volume = 0.0;
float pressure = 0.0;

const float flow_rate = 100 / 60; // flow rate [ml/s]

// Calculated volume
float volume_from_flow = 0.0;

// ---- PRINT ARRAYS FUNCTION ---------------------------------------------------------

void print_byte_array(uint8_t* array, uint16_t len) {
  uint16_t i = 0;
  Serial.print("0x");
  for (; i < len; i++) {
    Serial.print(array[i], HEX);
  }
}

// --- INITIALISE SCRIPT ---
void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(100);
  }
  Serial.println("Bladder Phantom Simulation");

  // initialise input ports
  pinMode(USER_BTN, INPUT_PULLUP);
  pinMode(SWITCH_PIN, INPUT);

  pinMode(PUMP_PIN, OUTPUT);
  pinMode(MCKIBBEN_VALVE_PIN, OUTPUT);
  pinMode(URETHRA_VALVE_PIN, OUTPUT);

  pinMode(LED_BUILTIN, OUTPUT);

  Wire.begin();      // for Qwiic Scale (I2C1)
  Wire2.begin();     // for Sensirion (I2C2)
//  Wire2.setClock(100000); // or try 400000

  // Sensirion SLF3S-4000B
  sensor.begin(Wire2, SLF3S_4000B_I2C_ADDR_08);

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
    
    // NEW CODE ----------
    // Test Mckibben
    Serial.println("Begin test Mckibben...");   
    digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to contract detrusor muscles
    delay(100);
    digitalWrite(MCKIBBEN_VALVE_PIN, LOW); // air compressor to contract detrusor muscles
    delay(100);
    Serial.println("End test Mckibben...");

    Serial.println("Begin test Urethra...");   
    digitalWrite(URETHRA_VALVE_PIN, HIGH); // air compressor to contract detrusor muscles
    delay(100);
    digitalWrite(URETHRA_VALVE_PIN, LOW); // air compressor to contract detrusor muscles
    delay(100);
    Serial.println("End test Urethra...");
    // --------------------

    // NEW CODE ----------
    if (myScale.available() == true) {
      int32_t currentReading = myScale.getReading();
      Serial.print("Raw reading: ");
      Serial.println(currentReading);
      Serial.print("Default offset: ");
      Serial.println(zeroOffset);
      zeroOffset = -currentReading;
      pressure = (currentReading + zeroOffset) / calibrationFactor;
      Serial.print("New offset: ");
      Serial.println(zeroOffset);
      Serial.print("Detrusor Pressure: ");
      Serial.println(pressure);
    }
    // --------------------

}

// --- START SIMULATION ---
void loop() {
  
  // MANUAL RESET
  int button_state = digitalRead(USER_BTN);
  int switch_state = digitalRead(SWITCH_PIN);

  // ---- MANUAL RESET ----------------------------------------------------------------

  if (button_state == LOW) {
    Serial.print("Manual Restart Initiated...");

    Wire.begin();      // for Qwiic Scale (I2C1)
    Wire2.begin();     // for Sensirion (I2C2)
  
    // Sensirion SLF3S-4000B
    sensor.begin(Wire2, SLF3S_4000B_I2C_ADDR_08);
  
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

    unsigned long last_cough_time = 0;
    unsigned long last_time = 0;
    unsigned long time_diff = 0;
    unsigned long new_time = 0;
    unsigned long void_start_time = 0;
    unsigned long cough_start_time = 0;
    unsigned long contract_start_time = 0;
    unsigned long void_check_time = 0;
    unsigned long cough_check_time = 0;
    unsigned long contract_check_time = 0;
    bool filling = false;
    bool voiding = false;
    bool void_check = false;
    bool cough_check = false;
    bool contract_check = false;
    float new_volume = 0.0;
    float volume = 0.0;
    float pressure = 0.0;

    digitalWrite(LED_BUILTIN, HIGH);  // Turn LED on
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
    delay(500);
  }

  // ---- MAIN CONTROL ----------------------------------------------------------------

  // Ensure the current row is within bounds
  if (switch_state == LOW) {
    
    if ((!filling) && (!voiding)) {
      Serial.println("Simulation Begin"); 
      last_time = millis();
      filling = true;
      Serial.println("Filling process started.");
      digitalWrite(PUMP_PIN, HIGH);
    }

    new_time = millis();
    time_diff = new_time - last_time;
     
    // air Flow transmitter: SFTE-5U-M5F-B-2.5K
    int analogValue = analogRead(AIRFLOW_PIN);
    float voltage = analogValue * (5.0 / 1023.0); // Convert analog reading to voltage
    float flowRate = ((voltage - voltageMin) / (voltageMax - voltageMin)) * (flowMax - flowMin) + flowMin;
  
    // Ensure flow rate is within expected bounds
    flowRate = constrain(flowRate, flowMin, flowMax);
  
    Serial.print(", Air Flow: ");
    Serial.print(flowRate);
    Serial.print(", Analog Rate: ");
    Serial.print(analogValue);
    Serial.print(" L/min");

    delay(350); // 20 too little , 500 too much SLIGHTLY
      
    // Sensirion SLF3S-4000B
    float aFlow = 0.0;
    float aTemperature = 0.0;
    uint16_t aSignalingFlags = 0;
    delay(20);
    error = sensor.readMeasurementData(INV_FLOW_SCALE_FACTORS_SLF3S_4000B, aFlow, aTemperature, aSignalingFlags);
    if (error != NO_ERROR) {
      Serial.print("Error trying to execute readMeasurementData(): ");
      errorToString(error, errorMessage, sizeof errorMessage);
      Serial.println(errorMessage);
  //    return;
    }
  
    Serial.print(", Water Flow: ");
    Serial.print(aFlow);
    Serial.print(", aTemperature: ");
    Serial.print(aTemperature);
    Serial.print(", aSignalingFlags: ");
    Serial.print(aSignalingFlags);
    
    // Qwiic Scale
    if (myScale.available() == true) {
      int32_t currentReading = myScale.getReading();
      pressure = (currentReading + zeroOffset) / calibrationFactor;
      Serial.print(", Detrusor Pressure: ");
      Serial.println(pressure);
    }

    // Volume
    volume_from_flow = (aFlow * 16.67) * (time_diff / 1000); // convert flow from L/min to ml/s, convet dt from ms to s

    Serial.print(", dTime (ms): ");
    Serial.print(time_diff);
    Serial.print(", Vol_Calc (ml): ");
    Serial.println(volume_from_flow, 1);

    // --- FILLING PHASE -------------------------------------------------------------------
  
    // Filling process
    if (filling) {
      new_volume = calcVolume(volume, time_diff, flow_rate);
      // Simulate coughing during filling - COMMENT OUT FOR RUN 2
      if (millis() - last_cough_time > 75000 && new_volume < volume_threshold) { // was 50000 for time between coughs
        // COUGH TEST;
        if (cough_check == 0) {
          Serial.println("Cough started.");
          digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); 
          cough_check = 1;
          cough_start_time = millis();
          }

        digitalWrite(MCKIBBEN_VALVE_PIN, HIGH);  
        cough_check_time = millis() - cough_start_time;

        if (cough_check_time > 1000){
          Serial.println("Cough ended release air now.");
          } 
        
        if (cough_check_time > cough_duration){
          digitalWrite(MCKIBBEN_VALVE_PIN, LOW);
          Serial.println("Cough ended.");
          last_cough_time = millis();
          cough_check = 0;
          }      
      }

      if (new_volume >= volume_threshold) {
        digitalWrite(PUMP_PIN, LOW);
        Serial.println("Volume threshold reached. Stopping pump.");
        filling = false;
        voiding = true;
        delay(2000); // Short delay before voiding
        }
      }


    // --- VOIDING PHASE -------------------------------------------------------------------
  
    if (voiding) {
      new_volume = 0.0;
      if (void_check == 0) {
        
        // DETRUSOR CONTRACTION
        if (contract_check == 0) {
          Serial.println("Voiding process started.");
          Serial.println("Contract detrusor started.");
          contract_check = 1;
          contract_start_time = millis();
          }

        digitalWrite(MCKIBBEN_VALVE_PIN, HIGH);  
        contract_check_time = millis() - contract_start_time;

        if (contract_check_time > contract_duration){
          digitalWrite(MCKIBBEN_VALVE_PIN, LOW);
          Serial.println("Contract detrusor ended.");
          void_check = 1;
          contract_check = 0;
          void_start_time = millis();
          }
        }

      else if (void_check == 1) { 
        digitalWrite(URETHRA_VALVE_PIN, HIGH);  
        void_check_time = millis() - void_start_time;
        }

      if (void_check_time > void_duration){
        digitalWrite(URETHRA_VALVE_PIN, LOW);
        Serial.println("Voiding process ended.");
        voiding = false;
        }       
      } 

    // --- PRINT ---------------------------------------------------------------
  
    // Print
    Serial.print("time = ");
    Serial.print(new_time, 1);
    Serial.print(", volume = ");
    Serial.print(new_volume*3, 1);
    Serial.print(", pressure = ");
    Serial.println(pressure, 1);

    // Update parameters
    volume = new_volume;
    last_time = new_time;

  }
  // --- PAUSE SIMULATION ----------------------------------------------------------------
  
  else if (switch_state == HIGH){
    Serial.println("Simulation Paused...");

    // digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to detrusor muscles open (show blowing)
    // digitalWrite(URETHRA_VALVE_PIN, HIGH);  // solenoid valve to urethra closed (empty)
    digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off
    } 
    
}

float calcVolume(float volume, float time, float flow_rate) { 
  float dV = flow_rate * time/1000; // [ml/s] * [ms]/1000 = [ml/s] * [s] = [ml]
  float new_volume = volume + dV; // [ml]
  return new_volume;  // [ml] 
}

