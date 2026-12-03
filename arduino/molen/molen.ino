#define SENSOR_PIN 27
#define LED_ONBOARD 2

int teller = 0;
int vorigeStand = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT_PULLUP);
  pinMode(LED_ONBOARD, OUTPUT);
  Serial.println("Hall-sensor test: breng een magneet in de buurt");
}

void loop() {
  int stand = digitalRead(SENSOR_PIN);

  // LOW = magneet gedetecteerd
  digitalWrite(LED_ONBOARD, stand == LOW ? HIGH : LOW);

  if (stand == LOW && vorigeStand == HIGH) {
    teller++;
    Serial.print("Magneet! Teller: ");
    Serial.println(teller);
  }
  vorigeStand = stand;
  delay(10);
}