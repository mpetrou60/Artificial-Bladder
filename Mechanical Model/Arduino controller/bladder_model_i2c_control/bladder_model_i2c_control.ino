#include <Wire.h>

// Define pins
const int buttonPin2 = 7;    // Push button connected to digital pin 3
const int switchPin = 4;     // Switch connected to digital pin 4
const int buttonPin1 = 3;    // Push button connected to digital pin 3
const int ledPin = 12;       // LED automatic control flag connected to digital pin 12

const int pumpPin = 9;           // Pin for controlling the peristaltic pump
const int solenoidValvePin = 2;  // Pin for controlling the solenoid valve
const int compressorPin = 6;     // Pin for controlling the air compressor

float mechVolume = 0.0;    // Current volume in the mechanical model
float mechPressure = 0.0;  // Measured pressure
float targetVolume = 0.0;  // Target volume from Python
float targetPMC = 0.0;     // Target PMC firing rate from Python
float targetSPN_P = 0.0;   // Target SPN pressure from Python
float pelvicFR = 0.0;      // Pelvic firing rate from Arduino 1

bool void_start = 0;
unsigned long lastTime = 0;
const float pumpFlowRate = 100.0 / 60.0; // Pump flow rate in ml/s
float voidRate = 0.0; // flow rate of voiding in ml/s
float mechVolumePrevious = 0.0; // previous volume
const float pi = 3.14159; // To however many digits you want.

void setup() {
  Wire.begin(8); // Join I2C bus as Slave with address 8
  Wire.onReceive(receivePressure); // Receive data from Arduino 1
  Serial.begin(9600);

  pinMode(pumpPin, OUTPUT);
  pinMode(solenoidValvePin, OUTPUT);
  pinMode(compressorPin, OUTPUT);

  digitalWrite(pumpPin, LOW);           // Initialize diaphragm pump as off
  digitalWrite(compressorPin, LOW);     // Initialize vacuum pump as off
  digitalWrite(solenoidValvePin, LOW);  // Initialize solenoid as off
}

void loop() {
// Check for target values from Python
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    if (data.indexOf(',') > 0) {
      int comma1 = data.indexOf(',');
      int comma2 = data.indexOf(',', comma1 + 1);

      targetVolume = data.substring(0, comma1).toFloat();
      targetPMC = data.substring(comma1 + 1, comma2).toFloat();
      targetSPN_P = data.substring(comma2 + 1).toFloat();

      Serial.print("Received: ");
      Serial.print("Target Volume=");
      Serial.print(targetVolume);
      Serial.print(", Target PMC=");
      Serial.print(targetPMC);
      Serial.print(", Target SPN_P=");
      Serial.println(targetSPN_P);
    }
  }

  // Control logic

  // Voiding Phase
  if ((targetPMC > 15) && (void_start == 0) || (void_start == 1)) { 
    digitalWrite(solenoidValvePin, HIGH);   // Open solenoid valve (urethra)
    digitalWrite(pumpPin, LOW);             // Stop pump
    digitalWrite(compressorPin, HIGH);      // Contract detrusor muscle

    // decrement volume
    voidRate = calcVoidFlow(mechPressure);
    mechVolume = calcMechVolume(-voidRate, mechVolumePrevious);

    if (void_start == 0) { void_start = 1; }                          // start of voiding phase
    else if (void_start == 1 && targetSPN_P < 0.1) {void_start = 0; } // end of voiding phase
  } 
  // Storage phase
  else { 
    digitalWrite(solenoidValvePin, LOW); // Close solenoid valve
    digitalWrite(compressorPin, LOW);    // Relax detrusor

    // Volume feedback control (PWM)
    if (mechVolumePrevious < targetVolume) {
      // increment volume
      mechVolume = calcMechVolume(pumpFlowRate, mechVolumePrevious);

      // switch persitaltic pump on
      digitalWrite(pumpPin, HIGH); 
    }
  }

  // update volume, pressure and pelvic firing rate to be transmitted to neural model
  mechVolumePrevious = mechVolume; // set previous value

  // scale mechPressure so that it is between 0 and 50 like the neural model.
  mechPressure = mechPressure * 2.3; // IF YOU CHANGE CALIBRATION THIS WILL ALSO NEED CHANGING

  // Calculate pelvic firing rate (PEL) based on polynomial fit
  pelvicFR = calculatePEL(mechPressure);

  // Send feedback to Python
  Serial.print(mechVolume);
  Serial.print(",");
  Serial.print(mechPressure);
  Serial.print(",");
  Serial.println(pelvicFR);

  delay(100); // Adjust as needed
}

void receivePressure(int howMany) {
  if (Wire.available() >= sizeof(mechPressure)) {
    Wire.readBytes((byte*)&mechPressure, sizeof(mechPressure));
  }
}

float calcMechVolume(float flow_rate, float mechVolumePrevious) {
  float dV = flow_rate * 0.1; // measured every 100ms so change in volume over 100ms
  mechVolume = mechVolumePrevious + dV;
  return mechVolume;
}

float calcVoidFlow(float mechPressure) {
  float D = 0.005; // diameter [m]
  float rho = 1000;  // fluid density [kg/m3]
  mechPressure = mechPressure * 98.0665; // pressure [Pa]
  float Q = (pi/4) * sq(D) * sqrt(2 * mechPressure / rho); // flow [m3/s]
  Q = Q * 1000000; // flow [ml/s]
}

float calculatePEL(float pressure) {
  // Polynomial from McGee and Gill Paper
  // float FRpel = (-3e-8 * pow(pressure, 5)) 
  //               + (1e-5 * pow(pressure, 4)) 
  //               - (1.5e-3 * pow(pressure, 3)) 
  //               + (7.9e-2 * pow(pressure, 2)) 
  //               - (0.6 * pressure);

  // Polynomisl from Fanag et al.'s Paper
  // calculate the lower bound of pelvic afferent firing rate
  float FRpel = (-0.8959764)  
                + (0.52 * pressure)
                - (0.003 * pow(pressure, 2))
                + (0.000015 * pow(pressure, 3)); 
  // define base firing for Pelvic afferents
  if (FRpel < 4) {FRpel = 4;}

  return FRpel;
}
