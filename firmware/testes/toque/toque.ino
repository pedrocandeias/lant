#include <Adafruit_NeoPixel.h>

#define LED_PIN      5
#define NUM_LEDS     17
#define TOUCH_PIN    T6  // GPIO32

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

const uint8_t numPalettes = 7;         // Total color palettes
const unsigned long paletteDuration = 40000;  // 40s per palette
const unsigned long fadeDuration = 3000;      // 3s fade between palettes

// Palette table (see previous response for color meanings)
const uint16_t baseHues[numPalettes] = {
  160 * 65536L / 360,  // Blue/Teal
  40  * 65536L / 360,  // Yellow/Orange
  90  * 65536L / 360,  // Green
  300 * 65536L / 360,  // Pink/Magenta
  250 * 65536L / 360,  // Purple/Lavender
  180 * 65536L / 360,  // Aqua/Cyan
  25  * 65536L / 360   // Amber/Peach
};

const uint16_t maxHues[numPalettes] = {
  200 * 65536L / 360,  // Blue/Teal
  60  * 65536L / 360,  // Yellow/Orange
  130 * 65536L / 360,  // Green
  340 * 65536L / 360,  // Pink/Magenta
  280 * 65536L / 360,  // Purple/Lavender
  210 * 65536L / 360,  // Aqua/Cyan
  35  * 65536L / 360   // Amber/Peach
};

const uint8_t saturations[numPalettes] = {
  220,  // Blue/Teal
  240,  // Yellow/Orange
  180,  // Green
  180,  // Pink/Magenta
  180,  // Purple/Lavender
  200,  // Aqua/Cyan
  200   // Amber/Peach
};

bool waveActive = false;
bool wasTouched = false;
unsigned long modeStartTime = 0;

void setup() {
  Serial.begin(115200);
  strip.begin();
  strip.show();
  setAllWhite();
}

void loop() {
  int touchValue = touchRead(TOUCH_PIN);
  bool isTouched = (touchValue < 80);

  // Toggle wave mode on touch
  if (isTouched && !wasTouched) {
    waveActive = !waveActive;
    if (waveActive) {
      modeStartTime = millis();
    }
    Serial.println(waveActive ? "Wave ON" : "Wave OFF");
    delay(200); // debounce
  }
  wasTouched = isTouched;

  if (waveActive) {
    showPaletteWaves();
  } else {
    setAllWhite();
  }

  delay(30);
}

void setAllWhite() {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, 255, 255, 255);
  }
  strip.show();
}

void showPaletteWaves() {
  unsigned long now = millis();
  unsigned long timeInMode = now - modeStartTime;
  unsigned long cycleTime = paletteDuration + fadeDuration;

  // Figure out which palettes we are fading between
  unsigned long timeInCycle = timeInMode % (numPalettes * cycleTime);
  uint8_t currentPalette = (timeInCycle / cycleTime) % numPalettes;
  uint8_t nextPalette    = (currentPalette + 1) % numPalettes;
  unsigned long timeInCurrent = timeInCycle % cycleTime;

  float fadeProgress;
  if (timeInCurrent < paletteDuration) {
    // No fade yet, show just the current palette
    fadeProgress = 0.0;
  } else {
    // Fading between currentPalette and nextPalette
    fadeProgress = float(timeInCurrent - paletteDuration) / fadeDuration;
    if (fadeProgress > 1.0) fadeProgress = 1.0;
  }

  // For each pixel, calculate color blended between currentPalette and nextPalette
  for (int i = 0; i < NUM_LEDS; i++) {
    // Hues for this pixel in both palettes
    uint16_t thisHueA = map(i, 0, NUM_LEDS - 1, baseHues[currentPalette], maxHues[currentPalette]);
    uint16_t thisHueB = map(i, 0, NUM_LEDS - 1, baseHues[nextPalette],    maxHues[nextPalette]);

    // Optionally: gentle shimmer
    unsigned long now = millis();
    thisHueA += (uint16_t)(sin((now / 3000.0) + i) * 400);
    thisHueB += (uint16_t)(sin((now / 3000.0) + i) * 400);

    // Blend hue and saturation
    uint16_t thisHue = (uint16_t)((1.0 - fadeProgress) * thisHueA + fadeProgress * thisHueB);
    uint8_t  thisSat = (uint8_t)((1.0 - fadeProgress) * saturations[currentPalette] + fadeProgress * saturations[nextPalette]);

    // Sine wave for brightness
    float wave = sin((now / 300.0) + (i * 0.5));
    uint8_t brightness = map(wave * 100, -100, 100, 60, 200);

    uint32_t color = strip.ColorHSV(thisHue, thisSat, brightness);
    strip.setPixelColor(i, color);
  }
  strip.show();
}
