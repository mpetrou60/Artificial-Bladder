#include "airflow_sensor.h"
#include "airpressure_sensor.h"
#include "pressure_transducer.h"
#include "liquidflow_sensor.h"
#include "motor_control.h"
#include "mckibben_control.h"
#include "neural_simulator_reduced.h"

#define AIRFLOW_SENSOR_PIN A0
#define AIRPRESSURE_SENSOR_PIN A1
#define SWITCH_PIN D8
#define PUMP_PIN D4
#define MCKIBBEN_VALVE_PIN D7
#define URETHRA_VALVE_PIN D10

#define LOOP_DELAY 100         // Adjust loop delay as needed
#define PMC_FR_THRESHOLD 14.0  // Threshold for voiding (solenoid activation)
#define PUMP_FLOW_RATE 100.0   // Peristaltic pump rate in mL/min

const int neural_simulator_rows = sizeof(neural_simulator) / sizeof(neural_simulator[0]);

unsigned long lastUpdatedTime = millis();
int void_flag = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("Phantom Bladder Model");

  // initialise sensors
  initAirflowSensor(AIRFLOW_SENSOR_PIN);
  initAirpressureSensor(AIRPRESSURE_SENSOR_PIN);
  initPressureTransducer();
  lastUpdatedTime = initLiquidFlowSensor();

  // initialise actuaors
  initMotorControl(PUMP_PIN);
  initMcKibbenControl(MCKIBBEN_VALVE_PIN);

  // initialise input ports
  pinMode(USER_BTN, INPUT_PULLUP);
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  // initialise output ports
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(URETHRA_VALVE_PIN, OUTPUT);
  digitalWrite(URETHRA_VALVE_PIN, LOW);
}

void loop() {

  // MANUAL RESET
  int button_state = digitalRead(USER_BTN);
  int switch_state = digitalRead(SWITCH_PIN);

  if (button_state == LOW) {
    Serial.print("Manual Restart Initiated...");

    // initialise sensors
    initAirflowSensor(AIRFLOW_SENSOR_PIN);
    initAirpressureSensor(AIRPRESSURE_SENSOR_PIN);
    initPressureTransducer();
    unsigned long lastUpdatedTime = initLiquidFlowSensor();

    // initialise actuaors
    initMotorControl(PUMP_PIN);
    initMcKibbenControl(MCKIBBEN_VALVE_PIN);
    digitalWrite(URETHRA_VALVE_PIN, LOW);  // solenoid valve to urethra closed

    digitalWrite(LED_BUILTIN, HIGH);  // Turn LED on
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);  // Turn LED off
    delay(500);
  }

  // Ensure the current row is within bounds
  static int index = 0;
  if ((index < neural_simulator_rows) && (switch_state == LOW)) {

    if (index == 0) { Serial.println("Simulation Begin"); }

    float airflow = readAirflow();
    float airpressure = readAirPressure();
    float liquidpressure = readLiquidPressure();
    float liquidflow = readLiquidflow();
    float liquidVolume = getLiquidVolume(liquidflow, lastUpdatedTime);

    // Compute pelvic afferent firing rate (pel_fr) from bladder pressure
    float bladder_pel_fr = calculatePelvicAfferentFR(liquidpressure);

    // Determine control values from neural simulator data
    float pel_fr = neural_simulator[index][0];
    float pmc_fr = neural_simulator[index][1];
    float vol_n = neural_simulator[index][2];
    float spn_p = neural_simulator[index][3];

    // Control peristaltic pump to match vol_n
    if (liquidVolume < vol_n) {
      setPumpSpeed(PUMP_FLOW_RATE);
    } else {
      setPumpSpeed(0);
    }

    // Actuate McKibben muscles based on bladder pressure and pelvic afferent firing rate
    controlMcKibben(spn_p, liquidpressure, pel_fr, bladder_pel_fr);

    // Control urethral solenoid valve based on pmc_fr threshold
    if ((pmc_fr > PMC_FR_THRESHOLD) | ((void_flag == 1) & (liquidVolume > vol_n))) {
        digitalWrite(URETHRA_VALVE_PIN, HIGH);  // Open urethra for voiding

        if (void_flag == 0) { void_flag = 1; }  // start of voiding phase
        else if (void_flag == 1 && spn_p < 0.1) {
          void_flag = 0;
        }  // end of voiding phase
      }
    else {
      digitalWrite(URETHRA_VALVE_PIN, LOW);  // Keep urethra closed
    }

    // Print debug info
    Serial.print("Bladder Pressure: "); Serial.print(liquidpressure);
    Serial.print(" | SPN_P: "); Serial.print(spn_p);
    Serial.print(" | Liquid Volume: "); Serial.print(liquidVolume);
    Serial.print(" | VOL_N: "); Serial.print(vol_n);
    Serial.print(" | Measured Pelvic: "); Serial.print(bladder_pel_fr);
    Serial.print(" | Pel_FR: "); Serial.print(pel_fr);
    Serial.print(" | Air Pressure: "); Serial.print(airpressure);
    Serial.print(" | Air Flow: "); Serial.print(airflow);
    Serial.print(" | Liquid Flow Rate: "); Serial.print(liquidflow);
    Serial.print(" | PMC_FR: "); Serial.println(pmc_fr);

    // Advance index for next timestep
    index ++;
    if (index >= sizeof(neural_simulator) / sizeof(neural_simulator[0])) {
      // Reset to the beginning after reaching the end of the array
      Serial.println("Restarting simulation...");
      index = 0;
    }

    delay(LOOP_DELAY);
  }

  else if (switch_state == HIGH) {
    Serial.println("Simulation Paused...");

    initMotorControl(PUMP_PIN);
    initMcKibbenControl(MCKIBBEN_VALVE_PIN);
    digitalWrite(URETHRA_VALVE_PIN, LOW);
  }
}

float calculatePelvicAfferentFR(float pressure) {
  pressure = pressure * 4;  // CHANGE WHEN CALIBRATED PROPERLY
  float FRpel = (-0.8959764)
                + (0.52 * pressure)
                - (0.003 * pow(pressure, 2))
                + (0.000015 * pow(pressure, 3));
  // define base firing for Pelvic afferents
  if (FRpel < 4) { FRpel = 4; }
  return FRpel;
}
