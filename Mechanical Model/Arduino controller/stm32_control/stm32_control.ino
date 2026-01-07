// --- SET UP CSV FILE ---
#include <Arduino.h>
#include "neural_simulator.h" // Include the header file

const int neural_simulator_rows = sizeof(neural_simulator) / sizeof(neural_simulator[0]);

// --- SET UP PRESSURE TRANSDUCER ---
#include <Wire.h>
#include "SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h"

NAU7802 myScale; // create instance of NAU7802 calss

// --- DEFINE PINS ---
const int SWITCH_PIN = D8;

const int PUMP_PIN = D7;
const int COMPRESSOR_PIN = D10;
const int URETHRA_PIN = D4;

// --- PARAMETERS (MAYBE MOVE TO HEADER FILE TO CLEAN UP) ---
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

// --- INITIALISE SCRIPT ---
void setup() {
  Serial.begin(9600);
  Serial.println("Phantom Bladder Model");

  // Initialise pressure transducer
  Wire.begin();
  if (myScale.begin() == false) {
    Serial.println("Scale not detected. Please check wiring. Freezing... ");
    while(1);
  }
  Serial.println("Scale detected");

  // initialise input ports
  pinMode(USER_BTN, INPUT_PULLUP);
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  // initialise output ports
  pinMode(LED_BUILTIN, OUTPUT); 
  pinMode(PUMP_PIN, OUTPUT); 
  pinMode(COMPRESSOR_PIN, OUTPUT); 
  pinMode(URETHRA_PIN, OUTPUT);   

  digitalWrite(PUMP_PIN, LOW); 
  digitalWrite(COMPRESSOR_PIN, LOW);
  digitalWrite(URETHRA_PIN, LOW); 

  delay(1000);
}

// --- START SIMULATION ---
void loop() {
  
  // MANUAL RESET
  int button_state = digitalRead(USER_BTN);
  int switch_state = digitalRead(SWITCH_PIN);

  if (button_state == LOW) {
    Serial.print("Manual Restart Initiated...");

    digitalWrite(COMPRESSOR_PIN, LOW); // air compressor to detrusor muscles off
    digitalWrite(URETHRA_PIN, LOW);  // solenoid valve to urethra closed
    digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off 
    
    current_row = 0;
    volume = 0.0;
    pressure = 0.0;
    pelvic = 0.0; 
    void_start = 0;
    
    digitalWrite(LED_BUILTIN, HIGH); // Turn LED on
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
    delay(500);
  }

  // Ensure the current row is within bounds
  if ((current_row < neural_simulator_rows) && (switch_state == LOW)) {
    
    if (current_row == 0) {Serial.println("Simulation Begin"); }

    // Set target values
    PEL_FR = neural_simulator[current_row][0];
    PMC_FR = neural_simulator[current_row][1];
    VOL_N = neural_simulator[current_row][2];  
    SPN_P = neural_simulator[current_row][3];

    // Print the values
    Serial.print("Row ");
    Serial.print(current_row);
    Serial.print(": PMC_FR = ");
    Serial.print(PMC_FR, 1);
    Serial.print(", VOL_N = ");
    Serial.print(VOL_N, 1);
    Serial.print(", SPN_P = ");
    Serial.print(SPN_P, 1);

    if (myScale.available() == true) {
        pressure = myScale.getReading(); // Read from pressure transducer
//    pressure = SPN_P;
    }

    Serial.print(", pressure = ");
    Serial.print(pressure, 1);

    pelvic = calcPelvic(pressure);

    Serial.print(", PEL_FR = ");
    Serial.print(PEL_FR, 1);
    Serial.print(", pelvic = ");
    Serial.println(pelvic, 1);

    // voiding phase
    if (((VOL_N < volume) & (void_start == 1)) || ((current_row > 7000) && (PMC_FR > 14) && (void_start == 0)) || ((current_row > 8272) && (void_start == 0))) {
      void_rate = calcVoidRate(SPN_P); // TO DO: CHECK THIS
      volume_time = calcVolume(volume, VOL_N, -void_rate); 
      digitalWrite(PUMP_PIN, LOW); // peristaltic pump off
      digitalWrite(URETHRA_PIN, HIGH); // solenoid valve to urethra open

      // COMMENT OUT DEPENDING ON IF YOU WANT NEURAL FEEDBACK OR NOT
      // Case 1: No neural feedback
      // digitalWrite(COMPRESSOR_PIN, HIGH); // air compressor to contract detrusor muscles

      // Case 2: Neural feedback
      // Pressure control only if PMC_FR > 15 (aka. voiding)?
      if ((PEL_FR > pelvic) || (SPN_P > pressure)) { 
        digitalWrite(COMPRESSOR_PIN, HIGH); // air compressor to contract detrusor muscles
       }  
      else { digitalWrite(COMPRESSOR_PIN, LOW); }

      delay(volume_time);

      if (void_start == 0) { void_start = 1; }                          // start of voiding phase
      else if (void_start == 1 && SPN_P < 0.1) {void_start = 0; } // end of voiding phase
    }

    // filling phase
    else if (VOL_N > volume) {
      volume_time = calcVolume(volume, VOL_N, flow_rate);
      digitalWrite(PUMP_PIN, HIGH); // peristaltic pump fills bladder
      digitalWrite(COMPRESSOR_PIN, LOW); // air compressor to detrusor muscles off
      digitalWrite(URETHRA_PIN, LOW); // solenoid valve to urethra closed
      delay(volume_time);
    }

    // stationary phase
    else if (VOL_N == volume) {
      digitalWrite(COMPRESSOR_PIN, LOW); // air compressor to detrusor muscles off
      digitalWrite(URETHRA_PIN, LOW);  // solenoid valve to urethra closed
      digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off  
      delay(100); // control sequence (vary delay so it is suitable)
    }
    
    // update current row  - THIS WILL HOPEFULLY BE FIXED BY PELVIC FR
    current_row += 10;
  
    // update volume
    volume = VOL_N;
  }
  else if (current_row > neural_simulator_rows) {
    // Reset to the beginning after reaching the end of the array
    Serial.println("Restarting simulation...");
    current_row = 0;

    delay(1000);
  }
  else if (switch_state == HIGH){
    Serial.println("Simulation Paused...");

    digitalWrite(COMPRESSOR_PIN, LOW); // air compressor to detrusor muscles off
    digitalWrite(URETHRA_PIN, LOW);  // solenoid valve to urethra closed
    digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off
    }
    
}

float calcVoidRate(float dP) { 
  // Q = (pi/4 * d^2 * sqrt(dP/rho));
  dP = dP * 98.0665; // convert pressure from [cmH2O] to [Pa]
  float pi = 3.14159265359;
  float d = 0.005; // diameter of orifice [m]
  float rho = 1000; // density of water [kg/m^3]
  float Q = (pi/4 * sq(d) * sqrt(2 * dP / rho)); // flow rate [m^3/s]
  return Q * 6e4; // * 1e6; => [ml/s] // void rate should be much faster than it is...
}

float calcVolume(float volume, float new_volume, float Q) { 
  // Q = dV/dt; Q = flow rate, dV = change in volume, dt = change in time
  float dV = new_volume - volume; // [ml]
  float dt = dV / Q; // [s]
  return dt * 1000 / 4.25;  // [ms] TO DO: WHY DO I NEED TO DIVIDE BY 4/4.25?
}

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
