// ESP32 Fixture Dwell-Time HMI | Sivasahoo
// Demonstration only: two dry contacts, display, no release actuator.
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "RecentCycles.h"

constexpr int TFT_CS = 27, TFT_DC = 26, TFT_RST = 25;
constexpr int PART_PIN = 32, RELEASE_PIN = 33;
constexpr uint32_t DWELL_MS = 10000, DEBOUNCE_MS = 35;
constexpr uint32_t MAX_HOLD_MS = 3600000, REFRESH_MS = 100;
constexpr uint8_t HISTORY_SIZE = 3;
Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);

constexpr uint16_t BG = 0x0842, PANEL = 0x18E3, MUTED = 0x9CF3;
enum State : uint8_t { WAIT_CLEAR, IDLE, HOLDING };

struct DebouncedContact {
  int pin;
  bool raw = false, active = false;
  uint32_t changed = 0;
  explicit DebouncedContact(int p) : pin(p) {}
  void begin(uint32_t now) {
    pinMode(pin, INPUT_PULLUP);
    raw = active = digitalRead(pin) == LOW;
    changed = now;
  }
  void update(uint32_t now) {
    bool sample = digitalRead(pin) == LOW;
    if (sample != raw) { raw = sample; changed = now; }
    if (sample != active && now - changed >= DEBOUNCE_MS) active = sample;
  }
};
DebouncedContact part(PART_PIN), releaseRequest(RELEASE_PIN);
State state = WAIT_CLEAR;
uint32_t started = 0, good = 0, early = 0, timedOut = 0, sequence = 0;
uint32_t lastElapsed = 0;
RecentCycles history;
bool historyDirty = true;

const char *label(Outcome outcome) {
  switch (outcome) {
    case READY: return "READY";
    case EARLY: return "EARLY";
    default: return "TIMEOUT";
  }
}
uint16_t outcomeColor(Outcome result) {
  return result == READY ? ILI9341_GREEN : (result == EARLY ? ILI9341_RED : ILI9341_ORANGE);
}
void increment(uint32_t &number) { if (number != UINT32_MAX) ++number; }
void formatTime(char *buf, size_t n, uint32_t ms) {
  snprintf(buf, n, "%lu.%lus", (unsigned long)(ms / 1000),
           (unsigned long)((ms / 100) % 10));
}
void finishCycle(uint32_t now, bool timeout, const char *source) {
  lastElapsed = timeout ? MAX_HOLD_MS : min(now - started, MAX_HOLD_MS);
  const Outcome result = timeout ? TIMEOUT : (lastElapsed >= DWELL_MS ? READY : EARLY);
  increment(sequence);
  if (result == READY) increment(good);
  else if (result == EARLY) increment(early);
  else increment(timedOut);
  history.add({sequence, lastElapsed, result});
  historyDirty = true;
  state = WAIT_CLEAR;
  Serial.printf("%lu,%lu,%s,%s\n", (unsigned long)sequence,
                (unsigned long)lastElapsed, label(result), source);
}

void drawField(int x, int y, int w, int h, uint8_t size,
               uint16_t color, const char *text) {
  tft.fillRect(x, y, w, h, PANEL);
  tft.setCursor(x + 4, y + 3);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.print(text);
}
void drawStatic() {
  tft.fillScreen(BG);
  tft.setTextWrap(false);
  tft.setTextColor(ILI9341_CYAN);
  tft.setTextSize(2);
  tft.setCursor(10, 8); tft.print("FIXTURE DWELL HMI");
  tft.setTextSize(1);
  tft.setTextColor(MUTED);
  tft.setCursor(10, 27); tft.print("HOLD TIME | OPERATOR INDICATION ONLY");
  tft.fillRoundRect(8, 42, 304, 118, 6, PANEL);
  tft.fillRoundRect(8, 164, 304, 68, 6, PANEL);
  tft.setTextColor(MUTED);
  tft.setCursor(14, 168); tft.print("RECENT RELEASES (LATEST FIRST)");
  tft.drawRect(14, 112, 292, 12, MUTED);
}

void drawHistory() {
  char line[48], timeText[16];
  for (uint8_t i = 0; i < HISTORY_SIZE; ++i) {
    if (i < history.count()) {
      const Cycle &c = history.at(i);
      formatTime(timeText, sizeof(timeText), c.elapsed);
      snprintf(line, sizeof(line), "#%lu   %-11s %s",
               (unsigned long)c.sequence, timeText, label(c.outcome));
      drawField(12, 180 + 16*i, 296, 15, 1, outcomeColor(c.outcome), line);
    } else drawField(12, 180 + 16*i, 296, 15, 1, MUTED, "--");
  }
}

void render(uint32_t now) {
  static char oldStatus[32] = "", oldTime[32] = "", oldSummary[64] = "", oldWindow[64] = "";
  static int lastBar = -1;
  static uint16_t oldStatusColor = 0, oldBarColor = 0;
  const uint32_t elapsed = state == HOLDING ? now - started : lastElapsed;
  const bool ready = state == HOLDING && elapsed >= DWELL_MS;
  const char *status;
  uint16_t statusColor = ILI9341_CYAN;
  if (state == IDLE) status = "INSERT PART";
  else if (state == HOLDING && !ready) { status = "HOLD IN FIXTURE"; statusColor = ILI9341_YELLOW; }
  else if (state == HOLDING) { status = "READY TO RELEASE"; statusColor = ILI9341_GREEN; }
  else { status = "CLEAR BOTH INPUTS"; statusColor = ILI9341_ORANGE; }

  char timeText[16], timeLine[32], summary[64];
  if (state == HOLDING && !ready) {
    formatTime(timeText, sizeof(timeText), DWELL_MS - elapsed);
    snprintf(timeLine, sizeof(timeLine), "REMAINING %s", timeText);
  } else if (state == HOLDING || history.count()) {
    formatTime(timeText, sizeof(timeText), elapsed);
    snprintf(timeLine, sizeof(timeLine), "%s %s", state == HOLDING ? "HELD" : "LAST", timeText);
  } else snprintf(timeLine, sizeof(timeLine), "TARGET %lus", (unsigned long)(DWELL_MS / 1000));
  if (strcmp(oldStatus,status) || oldStatusColor != statusColor) {
    drawField(12, 47, 296, 26, 2, statusColor, status);
    snprintf(oldStatus,sizeof(oldStatus),"%s",status); oldStatusColor = statusColor;
  }
  if (strcmp(oldTime,timeLine)) {
    drawField(12, 77, 296, 30, 2, ILI9341_WHITE, timeLine);
    snprintf(oldTime,sizeof(oldTime),"%s",timeLine);
  }
  const int bar = state == HOLDING ? (int)(min(elapsed,DWELL_MS) * 290ULL / DWELL_MS) : 0;
  const uint16_t barColor = ready ? ILI9341_GREEN : ILI9341_YELLOW;
  if (bar != lastBar || oldBarColor != barColor) {
    tft.fillRect(15, 113, 290, 10, BG);
    if (bar > 0) tft.fillRect(15, 113, bar, 10, barColor);
    lastBar = bar; oldBarColor = barColor;
  }
  snprintf(summary,sizeof(summary),"R:%lu E:%lu TO:%lu",
           (unsigned long)good,(unsigned long)early,(unsigned long)timedOut);
  if (strcmp(oldSummary,summary)) {
    drawField(12, 130, 296, 13, 1, MUTED, summary);
    snprintf(oldSummary,sizeof(oldSummary),"%s",summary);
  }
  if (historyDirty) {
    const WindowStats window = history.stats();
    char mean[16], line[64];
    if (window.measured) formatTime(mean, sizeof(mean), window.meanMs);
    else snprintf(mean, sizeof(mean), "--");
    if (window.count) {
      snprintf(line, sizeof(line), "N=%u READY %u%% | AVG R/E %s",
               (unsigned)window.count, (unsigned)window.readyPercent(), mean);
    } else snprintf(line, sizeof(line), "LAST 10: NO DECISIONS");
    if (strcmp(oldWindow, line)) {
      drawField(12, 144, 296, 13, 1, ILI9341_CYAN, line);
      snprintf(oldWindow, sizeof(oldWindow), "%s", line);
    }
    drawHistory();
    historyDirty = false;
  }
}
void setup() {
  Serial.begin(115200);
  SPI.begin(18, 19, 23, TFT_CS);
  tft.begin();
  tft.setRotation(1); // Landscape: 320 x 240.
  drawStatic();
  const uint32_t now = millis();
  part.begin(now); releaseRequest.begin(now);
  state = WAIT_CLEAR; // Do not arm with contacts active at startup.
  Serial.println("cycle,held_ms,result,event");
}
void loop() {
  const uint32_t now = millis();
  part.update(now); releaseRequest.update(now);
  switch (state) {
    case WAIT_CLEAR:
      if (!part.active && !releaseRequest.active && !part.raw && !releaseRequest.raw) state = IDLE;
      break;
    case IDLE:
      // A release held before insertion is not a valid cycle.
      if (releaseRequest.active || releaseRequest.raw) state = WAIT_CLEAR;
      else if (part.active) { started = now; state = HOLDING; }
      break;
    case HOLDING:
      if (now - started >= MAX_HOLD_MS) finishCycle(now, true, "TIME_LIMIT");
      else if (releaseRequest.active || !part.active)
        finishCycle(now, false, releaseRequest.active ? "REQUEST" : "REMOVAL");
      break;
  }
  static uint32_t oldRefresh = 0;
  if (now - oldRefresh >= REFRESH_MS) {
    oldRefresh = now; render(now);
  }
}
