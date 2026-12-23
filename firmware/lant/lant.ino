// LANT: candeeiro de ambiente com ESP32 e fita WS2812B.
// Ponto de toque (parafuso metálico na base, ligado ao pino D32):
//   toque curto: liga, ou muda entre luz branca e "wave light"
//   toque longo (1 s): desliga a luz
// O carácter '1' recebido por Bluetooth faz o mesmo que um toque curto.
// Precisa de um ESP32 original: a leitura do toque e o Bluetooth clássico são próprios dele.
#include <Adafruit_NeoPixel.h>

#define USAR_BLUETOOTH 1   // 0 para usar só o toque
#if USAR_BLUETOOTH
#include <BluetoothSerial.h>
BluetoothSerial SerialBT;
#endif

#define LED_PLACA 2
#define LED_PIN     5
#define NUM_LEDS    17
// Nível do branco (0-255). A 255, os 17 LEDs podem pedir cerca de 1 A a 5 V,
// perto do limite do conversor MT3608 quando a bateria está fraca.
#define WHITE_LEVEL 160

#define TOUCH_PIN   32
// Fração do valor de repouso: ao tocar, a leitura desce.
// Se não reagir, sobe TOQUE_INICIO (até 0.90); se disparar sozinho, desce-o.
#define TOQUE_INICIO 0.75
#define TOQUE_FIM    0.85
#define TOQUE_LONGO  1000    // ms
#define TOQUE_PRESO  10000   // ms até voltar a calibrar, se a leitura ficar presa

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

enum Modo { DESLIGADO, BRANCO, ONDA };
Modo modo = BRANCO;   // acende em branco quando se liga o interruptor

float repouso = 0;      // leitura sem toque
float leitura = 0;
bool tocado = false;
bool toqueUsado = false; // este toque já fez alguma coisa
uint8_t confirmacoes = 0;
unsigned long inicioToque = 0;

unsigned long modeStartTime = 0;

void setup() {
  Serial.begin(115200);
#if USAR_BLUETOOTH
  SerialBT.begin("ESP32Lamp"); // nome que aparece ao emparelhar o telemóvel
#endif
  strip.begin();
  strip.show();
  setAllWhite();

  pinMode(LED_PLACA, OUTPUT);
  digitalWrite(LED_PLACA, HIGH);

  calibrarToque();
}

void loop() {
  // Leituras do toque no monitor série, para ajustar TOQUE_INICIO
  if (millis() - lastStatusTime > 1000) {
    Serial.printf("toque: %.0f, repouso: %.0f, modo: %d\n", leitura, repouso, (int)modo);
    lastStatusTime = millis();
  }

  lerToque();

#if USAR_BLUETOOTH
  // A app envia '1' sem mudança de linha, por isso lê-se carácter a carácter.
  while (SerialBT.available()) {
    if (SerialBT.read() == '1') mudarModo();
  }
#endif

  if (modo == ONDA) {
    showPaletteWaves();
  } else if (modo == BRANCO) {
    setAllWhite();
  } else {
    strip.clear();
    strip.show();
  }
  delay(30);
}

// Desligado -> branco -> onda -> branco ...
void mudarModo() {
  if (modo == BRANCO) {
    modo = ONDA;
    modeStartTime = millis();
  } else {
    modo = BRANCO;
  }
}

void calibrarToque() {
  float soma = 0;
  for (int i = 0; i < 20; i++) {
    soma += touchRead(TOUCH_PIN);
    delay(10);
  }
  repouso = soma / 20;
}

void lerToque() {
  leitura = touchRead(TOUCH_PIN);
  unsigned long agora = millis();

  // Só muda de estado com 2 leituras seguidas, para ignorar ruído
  bool mudou = tocado ? leitura > repouso * TOQUE_FIM : leitura < repouso * TOQUE_INICIO;
  confirmacoes = mudou ? confirmacoes + 1 : 0;

  if (confirmacoes >= 2) {
    confirmacoes = 0;
    tocado = !tocado;
    if (tocado) {
      inicioToque = agora;
      toqueUsado = false;
      if (modo == DESLIGADO) {   // liga logo ao tocar
        mudarModo();
        toqueUsado = true;
      }
    } else if (!toqueUsado) {    // toque curto: atua ao largar
      mudarModo();
    }
  } else if (tocado) {
    if (!toqueUsado && agora - inicioToque >= TOQUE_LONGO) {
      modo = DESLIGADO;
      toqueUsado = true;
    }
    if (agora - inicioToque >= TOQUE_PRESO) {
      repouso = leitura;
      tocado = false;
      confirmacoes = 0;
    }
  } else if (!mudou) {
    // Acompanha a humidade e a temperatura: sobe depressa, desce devagar
    repouso += (leitura - repouso) * (leitura > repouso ? 0.05 : 0.002);
  }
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
