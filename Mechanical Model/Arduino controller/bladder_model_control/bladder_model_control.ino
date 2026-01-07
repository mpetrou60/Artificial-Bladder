// --- SET UP PRESSURE TRANSDUCER ---
#include "HX711.h" //This library can be obtained here http://librarymanager/All#Avia_HX711

#define calibration_factor 11280

#define LOADCELL_DOUT_PIN  D3
#define LOADCELL_SCK_PIN  D2

HX711 scale;

// --- DEFINE PINS ---
const int SWITCH_PIN = D15;

const int PUMP_PIN = D4;
const int COMPRESSOR_PIN = D7;
const int URETHRA_PIN = PC6;

// --- DEFINE MODEL PARAMETERS ---

// Constants
const float volume_threshold = 125.0; // Maximum volume in mL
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

void setup() {
  Serial.begin(9600);
  Serial.println("Phantom Bladder Model");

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

   // Initialise pressure transducer
   scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
   scale.set_scale(calibration_factor); //This value is obtained by using the SparkFun_HX711_Calibration sketch
   scale.tare();  // Assuming there is no weight on the scale at start up, reset the scale to 0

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
    
    digitalWrite(LED_BUILTIN, HIGH); // Turn LED on
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
    delay(500);
  }

  // AUTOMATIC CASE
  else if (switch_state == LOW) {

    if ((!filling) && (!voiding)) {
      Serial.println("Simulation Begin"); 
      last_time = millis();
      filling = true;
      Serial.println("Filling process started.");
      digitalWrite(PUMP_PIN, HIGH);
    }

    new_time = millis();
    time_diff = new_time - last_time;

    pressure = scale.get_units(); // read from pressure transducer

    // Filling process
    if (filling) {
      new_volume = calcVolume(volume, time_diff, flow_rate);
      // Simulate coughing during filling - COMMENT OUT FOR RUN 2
      if (millis() - last_cough_time > 50000 && new_volume < volume_threshold) {
        // COUGH TEST;
        if (cough_check == 0) {
          Serial.println("Cough started.");
          digitalWrite(COMPRESSOR_PIN, HIGH); 
          cough_check = 1;
          cough_start_time = millis();
          }

        digitalWrite(COMPRESSOR_PIN, HIGH);  
        cough_check_time = millis() - cough_start_time;

        if (cough_check_time > 1000){
          Serial.println("Cough ended release air now.");
          } 
        
        if (cough_check_time > cough_duration){
          digitalWrite(COMPRESSOR_PIN, LOW);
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

    // Voiding process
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

        digitalWrite(COMPRESSOR_PIN, HIGH);  
        contract_check_time = millis() - contract_start_time;

        if (contract_check_time > contract_duration){
          digitalWrite(COMPRESSOR_PIN, LOW);
          Serial.println("Contract detrusor ended.");
          void_check = 1;
          contract_check = 0;
          void_start_time = millis();
          }
        }

      else if (void_check == 1) { 
        digitalWrite(URETHRA_PIN, HIGH);  
        void_check_time = millis() - void_start_time;
        }

      if (void_check_time > void_duration){
        digitalWrite(URETHRA_PIN, LOW);
        Serial.println("Voiding process ended.");
        voiding = false;
        }       
      } 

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
  else if (switch_state == HIGH){
    Serial.println("Simulation Paused...");

    digitalWrite(COMPRESSOR_PIN, LOW); // air compressor to detrusor muscles off
    digitalWrite(URETHRA_PIN, LOW);  // solenoid valve to urethra closed
    digitalWrite(PUMP_PIN, LOW);  // peristaltic pump off
    }
}

float calcVolume(float volume, float time, float flow_rate) { 
  float dV = flow_rate * time/1000; // [ml/s] * [ms]/1000 = [ml/s] * [s] = [ml]
  float new_volume = volume + dV; // [ml]
  return new_volume;  // [ml] 
}

float readPressure() {
  // Read pressure from the sensor
  int pressure = scale.get_units(); // Read from pressure transducer
  return pressure; // (calibration needed)
}
