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

// ---- NEURAL SIMULATOR -------------------------------------------------------------

#include "neural_simulator.h"
const int neural_simulator_rows = sizeof(neural_simulator) / sizeof(neural_simulator[0]);

// ---- TIME PARAMETERS --------------------------------------------------------------

unsigned long lastUpdatedTime = millis();

// --- PARAMETERS (MAYBE MOVE TO HEADER FILE TO CLEAN UP) ----------------------------

int current_row = 0; // row of csv file, first row is header

// target parameters from neural simulator
float VOL_N = 0.0;
float PMC_FR = 0.0;
float SPN_P = 0.0;
float PEL_FR = 0.0;

// phantom bladder sensed parameters
float volume = 0.0;
float pressure = 0.0;
float pelvic = 0.0;

const float flow_rate = 100 / 60; // flow rate [ml/s]

float volume_time = 0.0; // [ms]
float void_rate = 0.0; // flow rate [ml/s]
int void_start = 0; 

// Time to print
unsigned long time_to_print = millis();
unsigned long time_print_start = millis();
unsigned long last_time_to_print = millis();
unsigned long dt_print = millis();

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

// ---- SETUP FUNCTION ---------------------------------------------------------------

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
    
    // NEW CODE ----------
    // Set-up time
    lastUpdatedTime = millis();
    time_print_start = millis();
    // --------------------

}

// ---- MAIN LOOP - START SIMULATION ---------------------------------------------------

void loop() {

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

    current_row = 0;
    volume = 0.0;
    pressure = 0.0;
    pelvic = 0.0; 
    void_start = 0;
    // NEW CODE ----------
    // Set-up time
    lastUpdatedTime = millis();
    time_print_start = millis();
    // --------------------

    digitalWrite(LED_BUILTIN, HIGH);  // Turn LED on
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
    delay(500);
  }

  // ---- MAIN CONTROL ----------------------------------------------------------------

  // Ensure the current row is within bounds
  if ((current_row < neural_simulator_rows) && (switch_state == LOW)) {

    if (current_row == 0) { Serial.println("Simulation Begin"); }

    // Determine control values from neural simulator data
    PEL_FR = neural_simulator[current_row][0];
    PMC_FR = neural_simulator[current_row][1];
    VOL_N = neural_simulator[current_row][2];
    SPN_P = neural_simulator[current_row][3];

    // Print the values
    Serial.print("Row: ");
    Serial.print(current_row);
    // NEW CODE ----------
    Serial.print(": Time: ");
    unsigned long tempTime = millis() - lastUpdatedTime;
    lastUpdatedTime = tempTime;
    Serial.print(tempTime);   
    // --------------------- 
    Serial.print(", PMC_FR: ");
    Serial.print(PMC_FR, 1);
    Serial.print(", VOL_N: ");
    Serial.print(VOL_N, 1);
    Serial.print(", SPN_P: ");
    Serial.print(SPN_P, 1);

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
  
    delay(500); // Wait half a second before next reading
    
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

    pelvic = calcPelvic(pressure);

    Serial.print(", PEL_FR: ");
    Serial.print(PEL_FR, 1);
    Serial.print(", pelvic: ");
    Serial.print(pelvic, 1);

    // Time
    time_to_print = millis();
    dt_print = time_to_print - last_time_to_print;
    last_time_to_print = time_to_print;

    // Volume
    volume_from_flow = (aFlow * 16.67) * (dt_print / 1000); // convert flow from L/min to ml/s, convet dt from ms to s

    Serial.print(", dTime (ms): ");
    Serial.print(dt_print);
    Serial.print(", Vol_Calc (ml): ");
    Serial.println(volume_from_flow, 1);
    
  // --- VOIDING PHASE -------------------------------------------------------------------
      if ((pressure > 40) || ((VOL_N < volume) & (void_start == 1)) || ((current_row > 4500) && (PMC_FR > 14) && (void_start == 0)) || ((current_row > 4500) && (void_start = 1))) {
      
        // --- STATIONARY PHASE ---------------------------------------------------------------
        if (current_row < 7000) { 
          Serial.println("Stationary Phase");
          digitalWrite(MCKIBBEN_VALVE_PIN, LOW); // air compressor to detrusor muscles off
          digitalWrite(URETHRA_VALVE_PIN, LOW);  // solenoid valve to urethra closed
          digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off  
          delay(100); // control sequence (vary delay so it is suitable)
        }

      else {
        Serial.println("Voiding Phase");
        void_rate = calcVoidRate(SPN_P); // TO DO: CHECK THIS
        volume_time = calcVolume(volume, VOL_N, -void_rate); 
        digitalWrite(PUMP_PIN, LOW); // peristaltic pump off
        digitalWrite(URETHRA_VALVE_PIN, HIGH); // solenoid valve to urethra open

        // COMMENT OUT DEPENDING ON IF YOU WANT NEURAL FEEDBACK OR NOT
        // Case 1: No neural feedback
  //       digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to contract detrusor muscles

        // Case 2: Neural feedback
        // Pressure control
        if ((PEL_FR > pelvic) || (SPN_P > pressure) || (void_start = 0)) { 
          digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to contract detrusor muscles
        }  
        else { digitalWrite(MCKIBBEN_VALVE_PIN, LOW); }

        delay(volume_time);

        void_start = 1;  // start of voiding phase
        if (SPN_P < 0.1 && current_row > 7000) { void_start = 0; } // end of voiding phase
      }
    }

    // --- FILLING PHASE -------------------------------------------------------------------
  
    else if (VOL_N > volume) {
//      aFlow = max(aFlow, float(0)); // assigns aFlow to be zero if negative
//      float flow_rate = aFlow / 60; // convert to m/s
      volume_time = calcVolume(volume, VOL_N, flow_rate);
      digitalWrite(PUMP_PIN, HIGH); // peristaltic pump fills bladder
      digitalWrite(MCKIBBEN_VALVE_PIN, LOW); // air compressor to detrusor muscles off
      digitalWrite(URETHRA_VALVE_PIN, LOW); // solenoid valve to urethra closed
      
      // Pressure control
      if (SPN_P > pressure) { 
        digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to contract detrusor muscles
       }  
      else { digitalWrite(MCKIBBEN_VALVE_PIN, LOW); }
      
      delay(volume_time);
    }

    // // --- STATIONARY PHASE ---------------------------------------------------------------
  
    // else if (VOL_N == volume) {
    //   digitalWrite(MCKIBBEN_VALVE_PIN, LOW); // air compressor to detrusor muscles off
    //   digitalWrite(URETHRA_VALVE_PIN, LOW);  // solenoid valve to urethra closed
    //   digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off  
    //   delay(100); // control sequence (vary delay so it is suitable)
    // }
    
    // update current row  - THIS WILL HOPEFULLY BE FIXED BY PELVIC FR
    current_row += 20;
  
    // update volume
    volume = VOL_N;
  }

  // --- RESTART SIMULATION - END OF NEURAL SIMULATOR ROWS ------------------------------
  
  else if (current_row > neural_simulator_rows) {
    // Reset to the beginning after reaching the end of the array
    Serial.println("Restarting simulation...");
    current_row = 0;

    delay(1000);
  }

  // --- PAUSE SIMULATION ----------------------------------------------------------------
  
  else if (switch_state == HIGH){
    Serial.println("Simulation Paused...");

    last_time_to_print = millis();

    // digitalWrite(MCKIBBEN_VALVE_PIN, HIGH); // air compressor to detrusor muscles open (show blowing)
    // digitalWrite(URETHRA_VALVE_PIN, HIGH);  // solenoid valve to urethra closed (empty)
    digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off
    } 
}

// --- CALCULATE VOIDING RATE ----------------------------------------------------------
  
float calcVoidRate(float dP) { 
  // Q = (pi/4 * d^2 * sqrt(dP/rho));
  dP = dP * 98.0665; // convert pressure from [cmH2O] to [Pa]
  float pi = 3.14159265359;
  float d = 0.005; // diameter of orifice [m]
  float rho = 1000; // density of water [kg/m^3]
  float Q = (pi/4 * sq(d) * sqrt(2 * dP / rho)); // flow rate [m^3/s]
  return Q * 6e4; // * 1e6; => [ml/s] // void rate should be much faster than it is...
}

// --- CALCULATE VOLUME -----------------------------------------------------------------

float calcVolume(float volume, float new_volume, float Q) { 
  // Q = dV/dt; Q = flow rate, dV = change in volume, dt = change in time
  float dV = new_volume - volume; // [ml]
  float dt = dV / Q; // [s]
  return dt * 1000 / 4.25;  // [ms] TO DO: WHY DO I NEED TO DIVIDE BY 4/4.25?
}

// --- CALCULATE PELVIC FIRING RATE ------------------------------------------------------

float calcPelvic(float pressure) { 
  pressure = pressure * 4; // CHANGE WHEN CALIBRATED PROPERLY
  float FRpel = (-0.8959764)  
                + (0.52 * pressure)
                - (0.003 * pow(pressure, 2))
                + (0.000015 * pow(pressure, 3)); 
  // define base firing for Pelvic afferents
  if (FRpel < 4) {FRpel = 4;}
  return FRpel;
}
