# Verrekijker: RFID-lezer met OLED-scherm

De verrekijker zoekt een van twee wilgen, die elk een eigen RFID-tag hebben. Op het
scherm staat welke wilg de juiste is (die met het rode of het gele lint).

- **Juiste tag:** het scherm toont de code 30 seconden lang. Daarna wisselt de
  juiste wilg.
- **Andere wilg:** het scherm toont 3 seconden "Bijna! Niet deze wilg.".

## Onderdelen

- Adafruit Feather ESP32 V2
- RC522 RFID-module (13,56 MHz) met 2 tags of kaarten
- OLED-scherm 0,96" SSD1306, 128×64, I²C (adres `0x3C`)
- Breadboard en jumperdraden
- USB-C-kabel, of een LiPo-batterij op de JST-aansluiting van de Feather

## Aansluitingen

De opschriften hieronder zijn die op de Feather zelf. Tussen haakjes staat het
GPIO-nummer uit de sketch.

### RC522 (SPI)

| RC522     | Feather ESP32 V2   | Opmerking                          |
| --------- | ------------------ | ---------------------------------- |
| 3.3V      | 3V                 | **Nooit op USB/5V**, de RC522 is 3,3 V |
| GND       | GND                |                                    |
| SDA (SS)  | 33 (GPIO 33)       | Chip select                        |
| SCK       | SCK (GPIO 5)       |                                    |
| MOSI      | MO (GPIO 19)       |                                    |
| MISO      | MI (GPIO 21)       |                                    |
| RST       | A5 (GPIO 4)        |                                    |
| IRQ       | niet aansluiten    | Wordt niet gebruikt                |

### OLED SSD1306 (I²C)

| OLED | Feather ESP32 V2 | Opmerking   |
| ---- | ---------------- | ----------- |
| VCC  | 3V               |             |
| GND  | GND              |             |
| SDA  | SDA (GPIO 22)    |             |
| SCL  | SCL (GPIO 20)    |             |

De rode led op de Feather (pin 13) zit al op het bord. Er hoeft niets bij.

### Schema

```
                    Adafruit Feather ESP32 V2
                  ┌─────────────────────────┐
   RC522 3.3V ────┤ 3V                      │
   OLED  VCC  ────┤ 3V                      │
   RC522 GND  ────┤ GND                     │
   OLED  GND  ────┤ GND                     │
                  │                         │
   RC522 RST  ────┤ A5   (GPIO 4)           │
   RC522 SCK  ────┤ SCK  (GPIO 5)           │
   RC522 MOSI ────┤ MO   (GPIO 19)          │
   RC522 MISO ────┤ MI   (GPIO 21)          │
   RC522 SDA  ────┤ 33   (GPIO 33)          │
                  │                         │
   OLED  SDA  ────┤ SDA  (GPIO 22)          │
   OLED  SCL  ────┤ SCL  (GPIO 20)          │
                  │                         │
                  │ 13 = rode led (op bord) │
                  └─────────────────────────┘
```

De Feather heeft één 3V-pin en één GND-pin. Verdeel die over de power-rails van
het breadboard en sluit de RC522 en de OLED daarop aan.

## Let op

- **Alles op 3,3 V.** De RC522 en de ESP32 zijn niet 5V-tolerant. Gebruik de 3V-pin,
  niet USB of BAT.
- **SDA betekent twee dingen.** De pin "SDA" op de RC522 is de chip select van SPI
  en gaat naar pin **33**. De pin "SDA" op de OLED is de datalijn van I²C en gaat
  naar **SDA**. Verwissel ze niet.
- **STEMMA QT.** Zet je de OLED op de STEMMA QT-connector in plaats van op de
  header, dan krijgt hij pas stroom als GPIO 2 HIGH is (`NEOPIXEL_I2C_POWER`). Die
  pin zet de sketch niet aan. Sluit de OLED dus aan op de headerpinnen SDA, SCL en
  3V.
- **Korte draden voor SPI.** Lange of losse draden naar de RC522 geven leesfouten.
  De sketch initialiseert de lezer elke minuut opnieuw, maar een goede verbinding
  blijft het belangrijkst.
- **Leesafstand.** De RC522 leest maar tot ongeveer 3 à 5 cm. Er mag geen metaal
  tussen de antenne en de tag zitten.

## Testen

1. **Bibliotheken.** Installeer in de Arduino IDE **MFRC522** (GithubCommunity),
   **Adafruit SSD1306** en **Adafruit GFX**.
2. **Bord.** Kies "Adafruit Feather ESP32 V2" en open de seriële monitor op
   **115200 baud**.
3. **Opstarten nakijken.**

   | Wat je ziet                                   | Betekenis                                    |
   | --------------------------------------------- | -------------------------------------------- |
   | `RFID-lezer versie: 0x91` of `0x92`           | De RC522 is goed aangesloten                 |
   | `0x0` of `0xFF`                               | Controleer de SPI-draden en de 3V-voeding    |
   | De rode led knippert, "OLED niet gevonden!"   | Controleer SDA, SCL en VCC van het scherm    |

4. **UID's invullen.** Hou elke tag voor de lezer. De seriële monitor toont
   `Tag gelezen, UID: 9A:BD:AE:83`. Zet die UID's in de array `wilgen[]` in
   `verrekijker.ino`.
5. **Sneller testen.** Zet `TOONTIJD_SEC` op 10, dan hoef je niet telkens 30
   seconden te wachten.
