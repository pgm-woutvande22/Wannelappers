#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- Pinnen ------------------------------------------------------
// ELEGOO ESP32:          SDA 21, SCL 22
// Adafruit Feather V2:   SDA 22, SCL 20  (pas dan de twee regels hieronder aan)
#define SDA_PIN     21
#define SCL_PIN     22
#define SENSOR_PIN  27   // hall-sensor KY-003 (S)
#define LED_ONBOARD 2    // blauwe led op het ELEGOO-bordje (alleen foutmelding; Feather: 13)

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Scherm: rij 0-15 = GEEL, rij 16-63 = BLAUW
#define GEEL_Y   0
#define BLAUW_Y  16

// ---- Instellingen ------------------------------------------------
const int DOEL = 20;                     // aantal toeren (zet op 5 om sneller te testen)
const char* CODE = "8";                 // vervang door jouw codestuk
const unsigned long MIN_TUSSEN = 150;    // ms: een doorgang telt maar een keer
const int TOONTIJD_SEC = 30;             // hoe lang de code zichtbaar blijft
const unsigned long STILTE = 30000;      // 30 s niet draaien -> teller terug naar 0 (test: 10000)

const int BALK_MAX = 120;                // volle breedte van de balk in pixels
const int STAP_MS = 40;                  // tijd per animatiebeeld (25 fps)

// ---- Teller (wordt aangepast in de interrupt) --------------------
volatile int toeren = 0;
volatile unsigned long laatstePuls = 0;

void IRAM_ATTR puls() {
  unsigned long nu = millis();
  if (nu - laatstePuls >= MIN_TUSSEN) {
    toeren++;
    laatstePuls = nu;
  }
}

// ---- Hulpfunctie: tekst horizontaal centreren ---------------------
void midden(const char* tekst, int y, int grootte) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(grootte);
  display.getTextBounds(tekst, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, y);
  display.print(tekst);
}

// ---- Tekenen -----------------------------------------------------
int huidigeBreedte = 0;

const char* woordVoor(int t) {
  if (t >= DOEL) return "Gelukt!";
  if (t >= DOEL * 3 / 4) return "Bijna!";
  return "Draai!";
}

void tekenScherm(const char* woord, int breedte, bool balkZichtbaar = true) {
  display.clearDisplay();
  midden(woord, GEEL_Y, 2);                          // geel
  display.drawRoundRect(0, 18, 128, 46, 8, SSD1306_WHITE);  // blauw
  if (balkZichtbaar) {
    if (breedte > 12) {
      display.fillRoundRect(4, 22, breedte, 38, 6, SSD1306_WHITE);
    } else if (breedte > 0) {
      display.fillRect(4, 22, breedte, 38, SSD1306_WHITE);
    }
  }
  display.display();
}

void animeerBalk(int doelBreedte, const char* woord) {
  int stappen = 6;                       // 6 x 40 ms = +- 0,25 s
  int start = huidigeBreedte;
  for (int i = 1; i <= stappen; i++) {
    int b = start + (doelBreedte - start) * i / stappen;
    tekenScherm(woord, b);
    delay(STAP_MS);
  }
  huidigeBreedte = doelBreedte;
}

void loopLeeg() {
  while (huidigeBreedte > 0) {
    huidigeBreedte -= 4;
    if (huidigeBreedte < 0) huidigeBreedte = 0;
    tekenScherm("Draai!", huidigeBreedte);
    delay(STAP_MS);
  }
}

void knipperGelukt() {
  for (int i = 0; i < 3; i++) {
    tekenScherm("Gelukt!", BALK_MAX, false);
    delay(250);
    tekenScherm("Gelukt!", BALK_MAX, true);
    delay(250);
  }
  delay(500);
}

void toonCode() {
  for (int s = TOONTIJD_SEC; s > 0; s--) {
    display.clearDisplay();
    midden("Gemalen!", GEEL_Y, 2);       // geel
    midden(CODE, BLAUW_Y + 8, 3);        // blauw, grote code
    char aftel[20];
    snprintf(aftel, sizeof(aftel), "Nog %d seconden", s);
    midden(aftel, 56, 1);                // blauw, onderaan
    display.display();
    delay(1000);
  }
}

void resetTeller() {
  noInterrupts();
  toeren = 0;
  interrupts();
  huidigeBreedte = 0;
  tekenScherm("Draai!", 0);
  Serial.println("Reset: teller op 0.");
}

// ---- Setup -------------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), puls, FALLING);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED niet gevonden! Controleer de bedrading.");
    pinMode(LED_ONBOARD, OUTPUT);
    while (true) {                       // led knippert = schermfout
      digitalWrite(LED_ONBOARD, !digitalRead(LED_ONBOARD));
      delay(200);
    }
  }
  display.setTextColor(SSD1306_WHITE);
  resetTeller();
}

// ---- Hoofdlus ----------------------------------------------------
int vorigeToeren = 0;

void loop() {
  noInterrupts();
  int t = toeren;
  unsigned long laatste = laatstePuls;
  interrupts();

  if (t > DOEL) t = DOEL;

  if (t != vorigeToeren) {               // er is gedraaid: balk animeren
    animeerBalk(map(t, 0, DOEL, 0, BALK_MAX), woordVoor(t));
    Serial.print("Toer ");
    Serial.println(t);
    vorigeToeren = t;
  }

  if (t >= DOEL) {                       // genoeg gemalen
    knipperGelukt();
    toonCode();
    resetTeller();
    vorigeToeren = 0;
    return;
  }

  if (t > 0 && millis() - laatste > STILTE) {   // niemand draait meer
    Serial.println("Niemand draait meer...");
    loopLeeg();
    resetTeller();
    vorigeToeren = 0;
    return;
  }

  delay(20);
}