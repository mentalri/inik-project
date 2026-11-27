/*
  IniK-Box - Name auf dem Display, RGB-LED blinkt, Taster steuern den Takt
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 4      schwarzer Taster, gegen GND
  GPIO 5      roter Taster, gegen GND
  GPIO 7      RGB-LED (WS2812B) auf dem C3 Mini
  GPIO 8      SDA (I2C)
  GPIO 10     SCL (I2C)

  Benoetigte Bibliotheken (Bibliotheksverwalter der Arduino IDE):
  U8g2, Adafruit NeoPixel

  Taster:
  - Schwarzer Taster (GPIO 4): blinkt schneller (interval wird kleiner)
  - Roter Taster (GPIO 5):    blinkt langsamer (interval wird groesser)
  - Am langsamen Ende stoppt das Blinken ganz; schwarzer Taster startet neu.
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_NeoPixel.h>

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

const int PIN_SCHW = 4;  // schwarz
const int PIN_ROT  = 5;  // rot
const int PIN_LED  = 7;  // RGB-LED

Adafruit_NeoPixel led(1, PIN_LED, NEO_GRB + NEO_KHZ800);

unsigned long previousMillis = 0;
unsigned long interval = 300;   // Millisekunden je Phase
bool ledState = false;          // leuchtet die LED gerade?
int  farbe = 0;                 // 0 rot, 1 gruen, 2 blau

bool blinkAktiv = true;         // ob die LED gerade blinkt

const unsigned long INTERVAL_MIN = 50;    // Untergrenze: 50 ms
const unsigned long INTERVAL_MAX = 2000;  // Obergrenze: 2000 ms
const unsigned long SCHRITT = 50;         // Änderung pro Tastendruck (50 ms)

unsigned long letzteTasterZeit = 0;       // fuer einfache Entprellung
const unsigned long TASTER_PAUSE = 200;   // min. Abstand zwischen Tastendrucken

void zeigeFarbe() {
  if (!ledState) {
    led.clear();
  } else if (farbe == 0) {
    led.setPixelColor(0, led.Color(255, 0, 0));
  } else if (farbe == 1) {
    led.setPixelColor(0, led.Color(0, 255, 0));
  } else {
    led.setPixelColor(0, led.Color(0, 0, 255));
  }
  led.show();
}

void setup() {
  Wire.begin(8, 10);

  pinMode(PIN_SCHW, INPUT_PULLUP);
  pinMode(PIN_ROT,  INPUT_PULLUP);

  display.begin();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(18, 30);
  display.print("Thore");
  display.sendBuffer();

  led.begin();
  led.setBrightness(40);   // volle Helligkeit blendet
  led.clear();
  led.show();
}

void loop() {
  unsigned long currentMillis = millis();

  // ---- Taster auswerten (LOW = gedrueckt, da INPUT_PULLUP) ----
  bool schwGedrueckt = digitalRead(PIN_SCHW) == LOW;
  bool rotGedrueckt  = digitalRead(PIN_ROT)  == LOW;

  if (schwGedrueckt && currentMillis - letzteTasterZeit > TASTER_PAUSE) {
    if (!blinkAktiv) {
      // Blinken war gestoppt: wieder starten
      blinkAktiv = true;
      interval = 300;
      previousMillis = currentMillis;
    } else if (interval > INTERVAL_MIN) {
      interval -= SCHRITT; // schneller blinken
    }
    letzteTasterZeit = currentMillis;
  }

  if (rotGedrueckt && currentMillis - letzteTasterZeit > TASTER_PAUSE) {
    if (blinkAktiv) {
      if (interval >= INTERVAL_MAX - SCHRITT) {
        // Langsamstes Ende erreicht: Blinken ganz anhalten
        blinkAktiv = false;
      } else {
        interval += SCHRITT; // langsamer blinken
      }
    }
    letzteTasterZeit = currentMillis;
  }

  // ---- Nicht-blockierendes Blinken (wie Blink without Delay) ----
  if (blinkAktiv && currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    ledState = !ledState;
    if (ledState) {
      farbe = (farbe + 1) % 3;
    }
    zeigeFarbe();
  }
}
