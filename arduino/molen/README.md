# Molen: hall-sensor test

Telt hoe vaak een magneet langs een hall-sensor komt. Hangt de magneet aan een
wiek van de molen, dan telt de sketch de omwentelingen. Zolang de magneet bij de
sensor is, brandt de ingebouwde led van de ESP32.

## Onderdelen

- ESP32 devboard (bv. ESP32 DevKit V1)
- Digitale hall-sensor met open-collector-uitgang, bv. A3144, of een module zoals
  KY-003
- Kleine neodymium-magneet
- Breadboard en jumperdraden
- USB-kabel voor voeding en de seriële monitor

## Aansluitingen

| Hall-sensor | ESP32   | Opmerking                                   |
| ----------- | ------- | ------------------------------------------- |
| VCC (+)     | 3V3     | Niet op 5V/VIN, zie hieronder               |
| GND (−)     | GND     |                                             |
| OUT (S)     | GPIO 27 | Interne pull-up staat aan (`INPUT_PULLUP`)  |

De ingebouwde led zit al op **GPIO 2**. Daarvoor hoef je niets aan te sluiten.

```
            ESP32 DevKit
         ┌───────────────┐
         │           3V3 ├──────────────┐
         │               │              │
         │           GND ├────────┐     │
         │               │        │     │
         │       GPIO 27 ├──┐     │     │
         │               │  │     │     │
         │  GPIO 2 (led) │  │     │     │
         └───────────────┘  │     │     │
                            │     │     │
                        ┌───┴─────┴─────┴───┐
                        │  OUT   GND   VCC  │
                        │    hall-sensor    │
                        └───────────────────┘
                                 ▲
                              magneet
                         (op de wiek, 2–10 mm)
```

### A3144 als losse component

Kijk tegen de bedrukte (platte) kant, met de pootjes naar beneden:

```
   ┌─────────┐
   │  A3144  │
   └─┬──┬──┬─┘
     1  2  3
    VCC GND OUT
```

## Belangrijk

- **3,3 V, geen 5 V.** De GPIO's van de ESP32 verdragen maar 3,3 V. Een module met
  een eigen pull-up naar 5 V zet 5 V op GPIO 27 en kan de pin beschadigen.
- **Pull-up.** De uitgang trekt naar GND als er een magneet is. In rust houdt de
  interne pull-up hem HIGH, dus een externe weerstand is niet nodig. Bij lange
  draden naar de molen kan een externe 10 kΩ van OUT naar 3V3 storing verminderen.
- **A3144 op 3,3 V.** Volgens de datasheet heeft de A3144 minstens 4,5 V nodig. Op
  3,3 V werkt hij vaak wel, maar niet gegarandeerd. Wil je zekerheid, neem dan een
  sensor die voor 3,3 V gemaakt is (bv. AH3144E of US5881).
- **Polariteit.** De A3144 reageert maar op één pool van de magneet. Gebeurt er
  niets, draai de magneet dan om.

## Werking van de sketch

| Pin     | Rol                                     |
| ------- | --------------------------------------- |
| GPIO 27 | Ingang van de hall-sensor, LOW = magneet |
| GPIO 2  | Ingebouwde led, brandt bij een magneet   |

- De sketch leest de sensor elke 10 ms.
- Bij de overgang van HIGH naar LOW verhoogt hij de teller en drukt hij
  `Magneet! Teller: n` af.
- Een magneet die blijft liggen telt dus maar één keer.

## Testen

1. Upload `molen.ino` naar de ESP32 (Arduino IDE, bord "ESP32 Dev Module").
2. Open de seriële monitor op **115200 baud**.
3. Breng de magneet bij de sensor. De led gaat aan en de teller loopt op.
