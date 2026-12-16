#include <M5Unified.h>

enum ScreenMode {
  SCREEN_COMPANION,
  SCREEN_TIMER
};

ScreenMode currentScreen = SCREEN_COMPANION;

// --- Palette rosa / pastello per la scena centrale ---
const uint16_t ACCENT_PINK       = M5.Display.color565(255, 120, 185); // Rosa acceso
const uint16_t ACCENT_CORAL_PINK = M5.Display.color565(255, 95, 160);  // Rosa corallo (timer attivo)
const uint16_t ACCENT_SOFT_PINK  = M5.Display.color565(255, 185, 220); // Rosa pastello (timer completato)

const uint16_t CLOUD_PINK_LIGHT  = M5.Display.color565(255, 200, 230); // Nuvolette rosa chiarissimo
const uint16_t CLOUD_PINK_SOFT   = M5.Display.color565(245, 155, 205); // Nuvolette rosa medio
const uint16_t CLOUD_LILAC_SOFT  = M5.Display.color565(235, 180, 250); // Nuvoletta centrale lilla-rosa
const uint16_t FLOWER_PETAL_1    = M5.Display.color565(255, 130, 190); // Petali rosa
const uint16_t FLOWER_PETAL_2    = M5.Display.color565(235, 165, 255); // Petali lilla-rosa
const uint16_t FLOWER_PETAL_3    = M5.Display.color565(255, 175, 215); // Petali rosa confetto
const uint16_t FLOWER_CENTER     = M5.Display.color565(255, 225, 105); // Centro giallo pastello
const uint16_t STAR_PINK_BRIGHT  = M5.Display.color565(255, 145, 205); // Stelline rosa brillante
const uint16_t STAR_CREAM_PINK   = M5.Display.color565(255, 215, 240); // Stelline rosa crema
const uint16_t STAR_GOLD_PASTEL  = M5.Display.color565(255, 235, 150); // Stelline oro pastello

// --- Timer normale (10 minuti = 600 secondi) ---
const int DEFAULT_TIMER_SECONDS = 10 * 60;
int timerTotalSeconds = DEFAULT_TIMER_SECONDS;
int remainingSeconds = DEFAULT_TIMER_SECONDS;
bool timerRunning = false;
bool timerFinished = false;
unsigned long lastTickMs = 0;

// Orologio locale (aggiornabile in futuro con NTP Wi-Fi)
int clockHour = 10;
int clockMinute = 30;
int clockSecond = 0;
unsigned long lastClockMs = 0;

// Animazione continua della fascia centrale (3 nuvolette)
unsigned long lastAnimMs = 0;
float cloudOffset1 = 0.0f;
float cloudOffset2 = 0.0f;
float cloudOffset3 = 0.0f;

M5Canvas sceneCanvas(&M5.Display);

void playStartTone() {
  M5.Speaker.tone(880, 90);
  delay(100);
  M5.Speaker.tone(1175, 120);
}

void playDoneTone() {
  for (int i = 0; i < 2; i++) {
    M5.Speaker.tone(1046, 120);
    delay(140);
    M5.Speaker.tone(1318, 160);
    delay(180);
  }
}

uint16_t getCurrentAccentColor() {
  if (timerFinished) return ACCENT_SOFT_PINK;
  if (timerRunning) return ACCENT_CORAL_PINK;
  return ACCENT_PINK;
}

void drawMiniFlower(int cx, int cy, int petalR, uint16_t petalColor) {
  if (petalR <= 0) return;
  const int ox[5] = {0, 9, 6, -6, -9};
  const int oy[5] = {-10, -3, 8, 8, -3};
  int scale = max(1, petalR / 3);

  for (int i = 0; i < 5; i++) {
    int px = cx + (ox[i] * scale) / 2;
    int py = cy + (oy[i] * scale) / 2;
    sceneCanvas.fillCircle(px, py, petalR, petalColor);
  }
  sceneCanvas.fillCircle(cx, cy, max(2, petalR - 1), FLOWER_CENTER);
}

void drawPinkCloud(int cx, int cy, int r, uint16_t cloudColor) {
  if (r <= 0) return;
  sceneCanvas.fillCircle(cx - r, cy + 2, (r * 3) / 4, cloudColor);
  sceneCanvas.fillCircle(cx, cy - 2, r, cloudColor);
  sceneCanvas.fillCircle(cx + r, cy + 2, (r * 3) / 4, cloudColor);
  sceneCanvas.fillRoundRect(cx - r, cy + 1, r * 2, (r * 3) / 4 + 2, max(2, r / 3), cloudColor);
}

void drawSparkleStar(int cx, int cy, int armLen, uint16_t starColor) {
  if (armLen <= 0) return;
  sceneCanvas.drawLine(cx, cy - armLen, cx, cy + armLen, starColor);
  sceneCanvas.drawLine(cx - armLen, cy, cx + armLen, cy, starColor);
  if (armLen >= 4) {
    int d = armLen / 2;
    sceneCanvas.drawLine(cx - d, cy - d, cx + d, cy + d, starColor);
    sceneCanvas.drawLine(cx - d, cy + d, cx + d, cy - d, starColor);
  }
  sceneCanvas.fillCircle(cx, cy, max(1, armLen / 3), starColor);
}

int cyclicPulse(unsigned long nowMs, unsigned long periodMs, unsigned long phaseOffsetMs, int maxVal) {
  unsigned long t = (nowMs + phaseOffsetMs) % periodMs;
  float half = periodMs * 0.5f;
  float factor = (t <= half) ? (t / half) : ((periodMs - t) / half);
  return (int)(factor * maxVal + 0.5f);
}

void drawCompanionScene(unsigned long nowMs) {
  int w = M5.Display.width();
  int h = M5.Display.height();
  int topY = 38;
  int bottomY = h - 32;
  int areaH = bottomY - topY;
  if (areaH < 56) areaH = 56;

  if (!sceneCanvas.createSprite(w, areaH)) {
    return;
  }
  sceneCanvas.fillScreen(TFT_BLACK);

  int spanW = w + 70;

  // 1. Tre nuvolette che scorrono a altezze e velocità diverse
  int c1x = ((int)cloudOffset1 % spanW) - 35;
  drawPinkCloud(c1x, max(14, areaH / 5), 9, CLOUD_PINK_LIGHT);

  int c3x = ((int)cloudOffset3 % spanW) - 35;
  drawPinkCloud(c3x, areaH / 2, 10, CLOUD_LILAC_SOFT); // Nuvoletta centrale

  int c2x = ((int)cloudOffset2 % spanW) - 35;
  drawPinkCloud(c2x, min(areaH - 14, (areaH * 4) / 5), 8, CLOUD_PINK_SOFT);

  // 2. Fiorellini sparsi (6 in totale a cicli sfalsati)
  drawMiniFlower(w / 5, max(16, areaH / 3), cyclicPulse(nowMs, 4200, 0, 4), FLOWER_PETAL_1);
  drawMiniFlower((w * 4) / 5, min(areaH - 16, (areaH * 2) / 3), cyclicPulse(nowMs, 4800, 1500, 4), FLOWER_PETAL_2);
  drawMiniFlower(w / 2, min(areaH - 14, (areaH * 4) / 5), cyclicPulse(nowMs, 5200, 2900, 3), FLOWER_PETAL_3);
  drawMiniFlower((w * 2) / 5, max(16, areaH / 2), cyclicPulse(nowMs, 4500, 800, 3), FLOWER_PETAL_2);
  drawMiniFlower((w * 3) / 5, max(16, areaH / 3), cyclicPulse(nowMs, 5000, 2200, 4), FLOWER_PETAL_1);
  drawMiniFlower(w / 4, min(areaH - 14, (areaH * 4) / 5), cyclicPulse(nowMs, 4600, 3600, 3), FLOWER_PETAL_3);

  // 3. Tripudio di stelline scintillanti (14 in totale: centro + tantissime ai lati)
  // Fascia centrale
  drawSparkleStar(w / 2 - 28, max(12, areaH / 6), cyclicPulse(nowMs, 2400, 300, 6), STAR_PINK_BRIGHT);
  drawSparkleStar(w / 2 + 34, max(14, areaH / 4), cyclicPulse(nowMs, 2800, 1100, 5), STAR_CREAM_PINK);
  drawSparkleStar(w / 3, min(areaH - 12, (areaH * 3) / 4), cyclicPulse(nowMs, 3200, 1900, 6), STAR_PINK_BRIGHT);
  drawSparkleStar((w * 2) / 3 + 12, min(areaH - 12, (areaH * 3) / 4), cyclicPulse(nowMs, 2600, 2500, 5), STAR_CREAM_PINK);
  drawSparkleStar(w / 2, max(14, areaH / 2), cyclicPulse(nowMs, 2500, 650, 5), STAR_GOLD_PASTEL);
  drawSparkleStar((w * 3) / 4 + 14, max(14, areaH / 5), cyclicPulse(nowMs, 3100, 1700, 4), STAR_PINK_BRIGHT);
  drawSparkleStar(w / 6 + 8, min(areaH - 12, (areaH * 3) / 5), cyclicPulse(nowMs, 2900, 3100, 5), STAR_CREAM_PINK);

  // Stelline extra ai lati sinistro e destro
  drawSparkleStar(16, max(10, areaH / 6), cyclicPulse(nowMs, 2100, 400, 5), STAR_GOLD_PASTEL);
  drawSparkleStar(24, areaH / 2 - 6, cyclicPulse(nowMs, 2700, 1300, 6), STAR_PINK_BRIGHT);
  drawSparkleStar(14, min(areaH - 10, (areaH * 5) / 6), cyclicPulse(nowMs, 2300, 2100, 4), STAR_CREAM_PINK);
  drawSparkleStar(42, max(12, areaH / 4), cyclicPulse(nowMs, 3000, 900, 4), STAR_PINK_BRIGHT);

  drawSparkleStar(w - 16, max(12, areaH / 5), cyclicPulse(nowMs, 2200, 750, 5), STAR_CREAM_PINK);
  drawSparkleStar(w - 26, areaH / 2 + 4, cyclicPulse(nowMs, 2600, 1800, 6), STAR_GOLD_PASTEL);
  drawSparkleStar(w - 18, min(areaH - 10, (areaH * 5) / 6), cyclicPulse(nowMs, 2400, 2800, 5), STAR_PINK_BRIGHT);

  sceneCanvas.pushSprite(0, topY);
  sceneCanvas.deleteSprite();
}

void drawFooterHints() {
  int w = M5.Display.width();
  int h = M5.Display.height();
  int barH = 26;
  int barY = h - barH;

  M5.Display.fillRect(0, barY, w, barH, TFT_DARKGREY);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(TFT_WHITE, TFT_DARKGREY);
  M5.Display.setCursor(12, barY + 9);
  M5.Display.print("A: Vista");
  M5.Display.setCursor(w / 2 - 36, barY + 9);
  M5.Display.print("B: Start/Pausa");
  M5.Display.setCursor(w - 64, barY + 9);
  M5.Display.print("C: Reset");
}

void drawProgressBar(int x, int y, int width, int height, uint16_t fgColor) {
  M5.Display.drawRoundRect(x, y, width, height, 4, TFT_SILVER);
  int innerW = width - 4;
  int fillW = 0;
  if (timerTotalSeconds > 0 && remainingSeconds > 0) {
    fillW = (innerW * remainingSeconds) / timerTotalSeconds;
  }
  M5.Display.fillRect(x + 2, y + 2, innerW, height - 4, TFT_BLACK);
  if (fillW > 0) {
    M5.Display.fillRect(x + 2, y + 2, fillW, height - 4, fgColor);
  }
}

void drawUI() {
  int w = M5.Display.width();
  int h = M5.Display.height();
  M5.Display.fillScreen(TFT_BLACK);

  uint16_t accent = getCurrentAccentColor();

  if (currentScreen == SCREEN_COMPANION) {
    M5.Display.setTextSize(3);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setCursor((w - 144) / 2, 8);
    M5.Display.printf("%02d:%02d:%02d", clockHour, clockMinute, clockSecond);

    drawCompanionScene(millis());

    if (timerRunning || timerFinished) {
      int m = remainingSeconds / 60;
      int s = remainingSeconds % 60;
      M5.Display.setTextSize(2);
      M5.Display.setCursor(16, h - 50);
      if (timerFinished) {
        M5.Display.setTextColor(ACCENT_SOFT_PINK, TFT_BLACK);
        M5.Display.print("Timer completato!");
      } else {
        M5.Display.setTextColor(ACCENT_CORAL_PINK, TFT_BLACK);
        M5.Display.printf("Timer: %02d:%02d", m, s);
      }
    }
  } else {
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(accent, TFT_BLACK);
    M5.Display.setCursor(16, 14);
    M5.Display.print("TIMER");

    int m = remainingSeconds / 60;
    int s = remainingSeconds % 60;
    M5.Display.setTextSize(5);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setCursor((w - 150) / 2, (h - 40) / 2 - 26);
    M5.Display.printf("%02d:%02d", m, s);

    drawProgressBar(16, (h - 40) / 2 + 22, w - 32, 12, accent);

    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    M5.Display.setCursor(16, h - 52);
    if (timerFinished) {
      M5.Display.print("Tempo scaduto");
    } else {
      M5.Display.print(timerRunning ? "In esecuzione" : "In pausa");
    }
  }

  drawFooterHints();
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(0);
  M5.Speaker.setVolume(120);
  int w = M5.Display.width();
  cloudOffset2 = (float)(w / 2);
  cloudOffset3 = (float)(w / 4);
  drawUI();
}

void loop() {
  M5.update();
  unsigned long now = millis();
  int w = M5.Display.width();

  if (M5.BtnA.wasPressed()) {
    currentScreen = (currentScreen == SCREEN_COMPANION) ? SCREEN_TIMER : SCREEN_COMPANION;
    M5.Speaker.tone(660, 50);
    drawUI();
  }

  if (M5.BtnB.wasPressed()) {
    if (timerFinished) {
      remainingSeconds = timerTotalSeconds;
      timerFinished = false;
      timerRunning = true;
    } else {
      timerRunning = !timerRunning;
    }
    lastTickMs = now;
    playStartTone();
    drawUI();
  }

  if (M5.BtnC.wasPressed()) {
    timerRunning = false;
    timerFinished = false;
    remainingSeconds = timerTotalSeconds;
    M5.Speaker.tone(520, 80);
    drawUI();
  }

  if (now - lastClockMs >= 1000) {
    lastClockMs += 1000;
    clockSecond++;
    if (clockSecond >= 60) {
      clockSecond = 0;
      clockMinute++;
      if (clockMinute >= 60) {
        clockMinute = 0;
        clockHour = (clockHour + 1) % 24;
      }
    }
    if (currentScreen == SCREEN_COMPANION) {
      M5.Display.setTextSize(3);
      M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
      M5.Display.setCursor((w - 144) / 2, 8);
      M5.Display.printf("%02d:%02d:%02d", clockHour, clockMinute, clockSecond);
    }
  }

  if (timerRunning && (now - lastTickMs >= 1000)) {
    lastTickMs += 1000;
    if (remainingSeconds > 1) {
      remainingSeconds--;
    } else {
      remainingSeconds = 0;
      timerRunning = false;
      timerFinished = true;
      playDoneTone();
    }
    drawUI();
  }

  if (now - lastAnimMs >= 60) {
    unsigned long dt = now - lastAnimMs;
    lastAnimMs = now;
    float speedFactor = timerRunning ? 1.5f : 1.0f;
    cloudOffset1 += (dt * 0.018f) * speedFactor;
    cloudOffset2 += (dt * 0.012f) * speedFactor;
    cloudOffset3 += (dt * 0.024f) * speedFactor;

    if (currentScreen == SCREEN_COMPANION) {
      drawCompanionScene(now);
    }
  }
}
