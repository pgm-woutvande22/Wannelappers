#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- Pinnen (Adafruit Feather ESP32 V2) --------------------------
#define SCK_PIN   5    // opschrift SCK
#define MISO_PIN  21   // opschrift MI
#define MOSI_PIN  19   // opschrift MO
#define SS_PIN    33   // opschrift 33  -> RC522 SDA
#define RST_PIN   4    // opschrift A5  -> RC522 RST

#define SDA_PIN   22   // opschrift SDA -> OLED SDA
#define SCL_PIN   20   // opschrift SCL -> OLED SCL

#define LED_ONBOARD 13 // rode led op de Feather (alleen voor foutmelding)

MFRC522 rfid(SS_PIN, RST_PIN);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Scherm: rij 0-15 = GEEL, rij 16-63 = BLAUW
#define GEEL_Y   0
#define BLAUW_Y  16

// ---- De twee wilgen ----------------------------------------------
// Vervang de UID's door die van je eigen tags (zie seriele monitor).
struct Wilg {
  byte uid[4];
  const char* code;
};

Wilg wilgen[2] = {
  { {0x9A, 0xBD, 0xAE, 0x83}, "6" },
  { {0xC6, 0x46, 0x70, 0x9E}, "6" }
};
const char* lintKleur[2] = { "RODE lint", "GELE lint" };

int actief = 0;
const int TOONTIJD_SEC = 30;             // zet op 10 om sneller te testen
unsigned long laatsteReset = 0;

// ---- Hulpfunctie: tekst horizontaal centreren ---------------------
void midden(const char* tekst, int y, int grootte) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(grootte);
  display.getTextBounds(tekst, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((128 - w) / 2, y);
  display.print(tekst);
}

// ---- Schermen ----------------------------------------------------
void toonHint() {
  display.clearDisplay();
  midden("Zoek...", GEEL_Y, 2);                  // geel
  midden("de knotwilg met het", BLAUW_Y + 6, 1); // blauw
  midden(lintKleur[actief], BLAUW_Y + 22, 2);    // blauw, groot
  display.display();
  Serial.print("Juiste wilg nu: ");
  Serial.println(lintKleur[actief]);
}

void toonCode() {
  for (int s = TOONTIJD_SEC; s > 0; s--) {
    display.clearDisplay();
    midden("Gevonden!", GEEL_Y, 2);              // geel
    midden(wilgen[actief].code, BLAUW_Y + 8, 3); // blauw, grote code
    char aftel[20];
    snprintf(aftel, sizeof(aftel), "Nog %d seconden", s);
    midden(aftel, 56, 1);                        // blauw, onderaan
    display.display();
    delay(1000);
  }
}

void toonFout() {
  display.clearDisplay();
  midden("Bijna!", GEEL_Y, 2);                   // geel
  midden("Niet deze wilg.", BLAUW_Y + 12, 1);    // blauw
  midden("Draai verder...", BLAUW_Y + 28, 1);    // blauw
  display.display();
  delay(3000);
}

// ---- RFID --------------------------------------------------------
int welkeWilg() {
  if (rfid.uid.size != 4) return -1;
  for (int w = 0; w < 2; w++) {
    bool gelijk = true;
    for (byte i = 0; i < 4; i++) {
      if (rfid.uid.uidByte[i] != wilgen[w].uid[i]) gelijk = false;
    }
    if (gelijk) return w;
  }
  return -1;
}

void printUid() {
  Serial.print("Tag gelezen, UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) Serial.print("0");
    Serial.print(rfid.uid.uidByte[i], HEX);
    if (i < rfid.uid.size - 1) Serial.print(":");
  }
  Serial.println();
}

void resetLezer() {
  rfid.PCD_Init();
  laatsteReset = millis();
}

// ---- Setup -------------------------------------------------------
void setup() {
  Serial.begin(115200);

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, SS_PIN);
  rfid.PCD_Init();

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED niet gevonden! Controleer de bedrading.");
    pinMode(LED_ONBOARD, OUTPUT);
    while (true) {
      digitalWrite(LED_ONBOARD, !digitalRead(LED_ONBOARD));
      delay(200);
    }
  }
  display.setTextColor(SSD1306_WHITE);

  Serial.print("RFID-lezer versie: 0x");
  Serial.println(rfid.PCD_ReadRegister(MFRC522::VersionReg), HEX);

  toonHint();
}

// ---- Hoofdlus ----------------------------------------------------
void loop() {
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    printUid();
    int w = welkeWilg();

    if (w == actief) {
      Serial.println("Juist!");
      toonCode();
      actief = 1 - actief;
      Serial.println("Gewisseld naar de andere wilg.");
    } else if (w != -1) {
      Serial.println("Andere wilg, nu niet de juiste.");
      toonFout();
    } else {
      Serial.println("Onbekende tag.");
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    resetLezer();
    toonHint();
  }

  if (millis() - laatsteReset > 60000) {
    resetLezer();
  }

  delay(200);
}