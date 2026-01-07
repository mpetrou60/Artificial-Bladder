// Define pins
const int waterpumpPin = 9;  // Diaphragm pump connected to digital pin 9 
const int buttonPin2 = 7;    // Push button connected to digital pin 3
const int airpumpPin = 6;    // Vacuum pump connected to digital pin 6 
const int switchPin = 4;     // Switch connected to digital pin 4
const int buttonPin1 = 3;    // Push button connected to digital pin 3
const int solenoidPin = 2;   // Solenoid control connected to digital pin 2

void setup() {

  pinMode(buttonPin1, INPUT_PULLUP);  // Enable internal pull-up resistor for the button
  pinMode(buttonPin2, INPUT_PULLUP);  // Enable internal pull-up resistor for the button
  pinMode(switchPin, INPUT);         // Set switch to input

  pinMode(waterpumpPin, OUTPUT);     // Set diaphragm pump pin as output
  pinMode(airpumpPin, OUTPUT);       // Set vacuum pump pin as output
  pinMode(solenoidPin, OUTPUT);      // Set solenoid pin as output

  digitalWrite(waterpumpPin, HIGH);   // Initialize diaphragm pump as off
  digitalWrite(airpumpPin, LOW);     // Initialize vacuum pump as off
  digitalWrite(solenoidPin, LOW);    // Initialize solenoid as off
}

void loop() {
  // Read the button state
  int buttonState1 = digitalRead(buttonPin1);
  int buttonState2 = digitalRead(buttonPin2);
  int switchState = digitalRead(switchPin);

  // If the switch is ON (logic HIGH)
  if (switchState == HIGH) {
    digitalWrite(waterpumpPin, HIGH);  // Turn on the water pump on (fill bladder)

    // Control air pump
    digitalWrite(airpumpPin, buttonState2 == LOW ? HIGH : LOW);
    digitalWrite(solenoidPin, LOW);   // Solenoid always off during filling


  } else {
    digitalWrite(waterpumpPin, LOW);   // Turn off the water pump off (bladder is full)

    // Control air pump
    digitalWrite(airpumpPin, buttonState2 == LOW ? HIGH : LOW);
    digitalWrite(solenoidPin, buttonState2 == LOW ? HIGH : LOW);  // Urethra behavior
  }

}