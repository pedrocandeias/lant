// LANT: candeeiro de ambiente com ESP32 e fita WS2812B.
// Alterna entre luz branca e "wave light" quando recebe o carácter '1' por Bluetooth.
// Precisa de um ESP32 original: os S2, S3 e C3 não têm Bluetooth clássico.
#include <Adafruit_NeoPixel.h>
#include <BluetoothSerial.h>

#define LED_PLACA 2
#define LED_PIN     5
#define NUM_LEDS    17
// Nível do branco (0-255). A 255, os 17 LEDs podem pedir cerca de 1 A a 5 V,
// perto do limite do conversor MT3608 quando a bateria está fraca.
#define WHITE_LEVEL 160

BluetoothSerial SerialBT;

unsigned long lastStatusTime = 0;

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

const uint8_t numPalettes = 7;
const unsigned long paletteDuration = 40000;
const unsigned long fadeDuration = 3000;

const uint16_t baseHues[numPalettes] = {
  160 * 65536L / 360,
  40  * 65536L / 360,
  90  * 65536L / 360,
  300 * 65536L / 360,
  250 * 65536L / 360,
  180 * 65536L / 360,
  25  * 65536L / 360
};

const uint16_t maxHues[numPalettes] = {
  200 * 65536L / 360,
  60  * 65536L / 360,
  130 * 65536L / 360,
  340 * 65536L / 360,
  280 * 65536L / 360,
  210 * 65536L / 360,
  35  * 65536L / 360
};

const uint8_t saturations[numPalettes] = {
  220,
  240,
  180,
  180,
  180,
  200,
  200
};

bool waveActive = false;
unsigned long modeStartTime = 0;

void setup() {
  Serial.begin(115200);
  SerialBT.begin("ESP32Lamp"); // This name appears when pairing on your phone
  strip.begin();
  strip.show();
  setAllWhite();

  pinMode(LED_PLACA, OUTPUT);
  digitalWrite(LED_PLACA, HIGH);

  Serial.println("Bluetooth device is ready to pair!");
}

void loop() {
  // Print status every 5 seconds
  if (millis() - lastStatusTime > 5000) {
    Serial.println("Lamp is running...");
    lastStatusTime = millis();
  }

  // Check for data from Bluetooth
  // A app envia '1' sem mudança de linha, por isso lê-se carácter a carácter.
  while (SerialBT.available()) {
    if (SerialBT.read() == '1') {
      waveActive = !waveActive; // Toggle wave mode
      if (waveActive) modeStartTime = millis();
      Serial.println(waveActive ? "Wave ON (Bluetooth toggled)" : "Wave OFF (Bluetooth toggled)");
    }
  }

  if (waveActive) {
    showPaletteWaves();
  } else {
    setAllWhite();
  }
  delay(30);
}

void setAllWhite() {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, WHITE_LEVEL, WHITE_LEVEL, WHITE_LEVEL);
  }
  strip.show();
}

void showPaletteWaves() {
  unsigned long now = millis();
  unsigned long timeInMode = now - modeStartTime;
  unsigned long cycleTime = paletteDuration + fadeDuration;

  unsigned long timeInCycle = timeInMode % (numPalettes * cycleTime);
  uint8_t currentPalette = (timeInCycle / cycleTime) % numPalettes;
  uint8_t nextPalette    = (currentPalette + 1) % numPalettes;
  unsigned long timeInCurrent = timeInCycle % cycleTime;

  float fadeProgress;
  if (timeInCurrent < paletteDuration) {
    fadeProgress = 0.0;
  } else {
    fadeProgress = float(timeInCurrent - paletteDuration) / fadeDuration;
    if (fadeProgress > 1.0) fadeProgress = 1.0;
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    uint16_t thisHueA = map(i, 0, NUM_LEDS - 1, baseHues[currentPalette], maxHues[currentPalette]);
    uint16_t thisHueB = map(i, 0, NUM_LEDS - 1, baseHues[nextPalette],    maxHues[nextPalette]);
    unsigned long now = millis();
    thisHueA += (uint16_t)(sin((now / 3000.0) + i) * 400);
    thisHueB += (uint16_t)(sin((now / 3000.0) + i) * 400);

    uint16_t thisHue = (uint16_t)((1.0 - fadeProgress) * thisHueA + fadeProgress * thisHueB);
    uint8_t  thisSat = (uint8_t)((1.0 - fadeProgress) * saturations[currentPalette] + fadeProgress * saturations[nextPalette]);

    float wave = sin((now / 300.0) + (i * 0.5));
    uint8_t brightness = map(wave * 100, -100, 100, 60, 200);

    uint32_t color = strip.ColorHSV(thisHue, thisSat, brightness);
    strip.setPixelColor(i, color);
  }
  strip.show();
}
