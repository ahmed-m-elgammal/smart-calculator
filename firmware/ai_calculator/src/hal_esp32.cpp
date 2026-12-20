// ESP32 implementation of the platform layer: ILI9341 over SPI, WiFi with
// reconnect, NTP clock, battery sense, and one HTTPS POST.
#include <Arduino.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "canvas.h"
#include "config.h"
#include "platform.h"
#include "secrets_defaults.h"

namespace calc {
namespace {

// ---------------------------------------------------------------- display ---
uint32_t g_bytesPushed = 0;
uint32_t g_bands = 0;
bool g_displayOk = false;


void writeCommand(uint8_t cmd) {
  digitalWrite(CALC_PIN_TFT_DC, LOW);
  digitalWrite(CALC_PIN_TFT_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(CALC_PIN_TFT_CS, HIGH);
}

void writeData(const uint8_t* data, size_t len) {
  digitalWrite(CALC_PIN_TFT_DC, HIGH);
  digitalWrite(CALC_PIN_TFT_CS, LOW);
  SPI.writeBytes(data, len);
  digitalWrite(CALC_PIN_TFT_CS, HIGH);
}

void writeData8(uint8_t d) { writeData(&d, 1); }

void setWindow(int x0, int y0, int x1, int y1) {
  uint8_t buf[4];
  writeCommand(0x2A);  // column address set
  buf[0] = (uint8_t)(x0 >> 8); buf[1] = (uint8_t)x0;
  buf[2] = (uint8_t)(x1 >> 8); buf[3] = (uint8_t)x1;
  writeData(buf, 4);

  writeCommand(0x2B);  // page address set
  buf[0] = (uint8_t)(y0 >> 8); buf[1] = (uint8_t)y0;
  buf[2] = (uint8_t)(y1 >> 8); buf[3] = (uint8_t)y1;
  writeData(buf, 4);

  writeCommand(0x2C);  // memory write
}

// The panel is 240x320; rotated it addresses 320 columns by 240 rows, and the
// calculator window shows the top 111 rows of that.
void initPanel() {
  if (CALC_PIN_TFT_RST >= 0) {
    pinMode(CALC_PIN_TFT_RST, OUTPUT);
    digitalWrite(CALC_PIN_TFT_RST, LOW);
    delay(20);
    digitalWrite(CALC_PIN_TFT_RST, HIGH);
    delay(120);
  }
  writeCommand(0x01);  // software reset
  delay(150);
  writeCommand(0x28);  // display off



  writeCommand(0xCF); { uint8_t d[] = {0x00, 0xC1, 0x30}; writeData(d, 3); }
  writeCommand(0xED); { uint8_t d[] = {0x64, 0x03, 0x12, 0x81}; writeData(d, 4); }
  writeCommand(0xE8); { uint8_t d[] = {0x85, 0x00, 0x78}; writeData(d, 3); }
  writeCommand(0xCB); { uint8_t d[] = {0x39, 0x2C, 0x00, 0x34, 0x02}; writeData(d, 5); }
  writeCommand(0xF7); { uint8_t d[] = {0x20}; writeData(d, 1); }
  writeCommand(0xEA); { uint8_t d[] = {0x00, 0x00}; writeData(d, 2); }
  writeCommand(0xC0); { uint8_t d[] = {0x23}; writeData(d, 1); }   // power 1
  writeCommand(0xC1); { uint8_t d[] = {0x10}; writeData(d, 1); }   // power 2
  writeCommand(0xC5); { uint8_t d[] = {0x3E, 0x28}; writeData(d, 2); }
  writeCommand(0xC7); { uint8_t d[] = {0x86}; writeData(d, 1); }
#if CALC_DISPLAY_ROTATION == 0
  writeCommand(0x36); { uint8_t d[] = {0x68}; writeData(d, 1); }   // MX|MV|BGR
#else
  writeCommand(0x36); { uint8_t d[] = {0xA8}; writeData(d, 1); }   // MY|MV|BGR
#endif
  writeCommand(0x3A); { uint8_t d[] = {0x55}; writeData(d, 1); }   // 16 bit
  writeCommand(0xB1); { uint8_t d[] = {0x00, 0x18}; writeData(d, 2); }
  writeCommand(0xB6); { uint8_t d[] = {0x08, 0x82, 0x27}; writeData(d, 3); }
  writeCommand(0xF2); { uint8_t d[] = {0x00}; writeData(d, 1); }
  writeCommand(0x26); { uint8_t d[] = {0x01}; writeData(d, 1); }

  writeCommand(0xE0);
  { uint8_t d[] = {0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
                   0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00}; writeData(d, 15); }
  writeCommand(0xE1);
  { uint8_t d[] = {0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
                   0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F}; writeData(d, 15); }

  writeCommand(0x11);  // sleep out
  delay(120);
  writeCommand(0x29);  // display on
  delay(20);
}

// ---------------------------------------------------------------- network ---
bool g_wifiUp = false;
const char* g_wifiStatus = "off";
char g_ssid[33] = "";
char g_pass[65] = "";
uint32_t g_nextAttempt = 0;
uint32_t g_backoffMs = 2000;
bool g_wifiStarted = false;

void updateWifiState() {
  wl_status_t st = WiFi.status();
  g_wifiUp = (st == WL_CONNECTED);
  switch (st) {
    case WL_CONNECTED: g_wifiStatus = "connected"; break;
    case WL_IDLE_STATUS: g_wifiStatus = "idle"; break;
    case WL_NO_SSID_AVAIL: g_wifiStatus = "no ssid"; break;
    case WL_CONNECT_FAILED: g_wifiStatus = "failed"; break;
    case WL_DISCONNECTED: g_wifiStatus = "disconnected"; break;
    default: g_wifiStatus = "connecting"; break;
  }
}

// ------------------------------------------------------------------ clock ---
bool g_timeSynced = false;

}  // namespace

uint32_t plat_millis() { return millis(); }
void plat_delay(uint32_t ms) { delay(ms); }

void plat_pin_mode_input_pullup(int pin) { pinMode(pin, INPUT_PULLUP); }
void plat_pin_mode_output(int pin) { pinMode(pin, OUTPUT); }
void plat_pin_write(int pin, int value) { digitalWrite(pin, value ? HIGH : LOW); }
int plat_pin_read(int pin) { return digitalRead(pin) ? 1 : 0; }

void plat_wifi_configure(const char* ssid, const char* pass) {
  snprintf(g_ssid, sizeof(g_ssid), "%s", ssid ? ssid : "");
  snprintf(g_pass, sizeof(g_pass), "%s", pass ? pass : "");
}

void plat_wifi_begin() {
  if (g_wifiStarted) return;
  g_wifiStarted = true;
  if (strlen(g_ssid) == 0) {
    // The Wokwi simulator provides this network out of the box, so a fresh
    // checkout runs with real internet before any credential is typed in.
    snprintf(g_ssid, sizeof(g_ssid), "Wokwi-GUEST");
    g_pass[0] = '\0';
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(g_ssid, g_pass);
  g_wifiStatus = "connecting";
  configTzTime(CALC_TZ, CALC_NTP_1, CALC_NTP_2);
}

void plat_wifi_tick(uint32_t nowMs) {
  updateWifiState();
  if (g_wifiUp) {
    g_backoffMs = 2000;
    return;
  }
  if (strlen(g_ssid) == 0) return;
  // Exponential backoff, capped: a dropped router should not be hammered.
  if (nowMs < g_nextAttempt) return;
  WiFi.disconnect();
  WiFi.begin(g_ssid, g_pass);
  g_nextAttempt = nowMs + g_backoffMs;
  g_backoffMs = g_backoffMs < 30000 ? g_backoffMs * 2 : 30000;
}

bool plat_wifi_up() { return g_wifiUp; }

int plat_wifi_rssi() { return g_wifiUp ? WiFi.RSSI() : 0; }

const char* plat_wifi_status() { return g_wifiStatus; }

void plat_wifi_off() {
  WiFi.disconnect(true);
  g_wifiUp = false;
  g_wifiStatus = "off";
}

int plat_battery_percent() {
#if CALC_PIN_VBAT >= 0
  int raw = analogRead(CALC_PIN_VBAT);
  float volts = (raw / 4095.0f) * 3.3f * CALC_VBAT_RATIO;
  // Rough LiPo curve: 3.3 V empty, 4.2 V full.
  float pct = (volts - 3.3f) / (4.2f - 3.3f) * 100.0f;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (int)pct;
#else
  return 100;
#endif
}

bool plat_battery_charging() { return false; }

bool plat_clock_hm(int* hh, int* mm) {
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;
  if (t.tm_year < 120) return false;
  *hh = t.tm_hour;
  *mm = t.tm_min;
  return true;
}

bool plat_display_begin() {
  pinMode(CALC_PIN_TFT_CS, OUTPUT);
  digitalWrite(CALC_PIN_TFT_CS, HIGH);
  pinMode(CALC_PIN_TFT_DC, OUTPUT);
  SPI.begin(CALC_PIN_TFT_SCK, CALC_PIN_TFT_MISO, CALC_PIN_TFT_MOSI, -1);
  SPI.beginTransaction(SPISettings(CALC_SPI_HZ, MSBFIRST, SPI_MODE0));
  initPanel();
  g_displayOk = true;
  return true;
}

void plat_display_flush(Canvas& c) {
  if (!g_displayOk) return;
  c.syncDirtyRows();
  if (!c.anyDirty()) return;

  // Pixels go out as a byte buffer in up to 8-row chunks. writeBytes() uses
  // the same DMA path as writePixels() on the ESP32, and it keeps the driver
  // on the plain SPI API, which is what the simulator models.
  static uint8_t pushBuf[kWidth * 8 * 2];

  int y = c.dirtyTop();
  while (y <= c.dirtyBottom()) {
    if (!c.rowDirty(y)) {
      ++y;
      continue;
    }
    int top = y, bottom = y;
    int x0 = c.rowMin(y), x1 = c.rowMax(y);
    while (bottom + 1 <= c.dirtyBottom() && c.rowDirty(bottom + 1)) {
      ++bottom;
      if (c.rowMin(bottom) < x0) x0 = c.rowMin(bottom);
      if (c.rowMax(bottom) > x1) x1 = c.rowMax(bottom);
    }
    int w = x1 - x0 + 1;
    setWindow(x0, top, x1, bottom);
    digitalWrite(CALC_PIN_TFT_DC, HIGH);
    digitalWrite(CALC_PIN_TFT_CS, LOW);
    const uint16_t* src = c.pixels();
    int rowsPerPush = kWidth * 8 * 2 / (w * 2);
    if (rowsPerPush < 1) rowsPerPush = 1;
    for (int row = top; row <= bottom;) {
      int chunk = bottom - row + 1;
      if (chunk > rowsPerPush) chunk = rowsPerPush;
      uint8_t* out = pushBuf;
      for (int r = 0; r < chunk; ++r) {
        const uint16_t* s = src + (row + r) * kWidth + x0;
        for (int i = 0; i < w; ++i) {
          *out++ = (uint8_t)(s[i] >> 8);
          *out++ = (uint8_t)(s[i] & 0xFF);
        }
      }
      SPI.writeBytes(pushBuf, (size_t)chunk * (size_t)w * 2u);
      g_bytesPushed += (uint32_t)chunk * (uint32_t)w * 2u;
      row += chunk;
    }
    digitalWrite(CALC_PIN_TFT_CS, HIGH);
    ++g_bands;
    y = bottom + 1;
  }
  c.resetDirty();
}

uint32_t plat_display_bytes_pushed() { return g_bytesPushed; }
uint32_t plat_display_band_count() { return g_bands; }

void plat_log(const char* msg) { Serial.println(msg); }

bool plat_sim_hold_model() { return false; }

bool plat_http_post(const char* host, uint16_t port, const char* path, const char* headerName,
                    const char* headerValue, const char* body, char* respBuf, int respSize,
                    int* respLen, int* statusOut, int timeoutMs) {
  *respLen = 0;
  *statusOut = 0;

  WiFiClientSecure client;
  client.setInsecure();  // Wokwi has no CA store; pin a root CA for production
  client.setTimeout(timeoutMs / 1000);

  HTTPClient http;
  String url = String("https://") + host + ":" + String(port) + path;
  if (!http.begin(client, url)) return false;
  http.setTimeout(timeoutMs);
  http.setConnectTimeout(8000);
  http.addHeader("Content-Type", "application/json");
  if (headerName && headerName[0]) http.addHeader(headerName, headerValue);

  int code = http.POST((uint8_t*)body, strlen(body));
  if (code <= 0) {
    http.end();
    return false;
  }
  *statusOut = code;

  WiFiClient* stream = http.getStreamPtr();
  int total = 0;
  uint32_t lastData = millis();
  while (http.connected() && total < respSize - 1) {
    size_t avail = stream->available();
    if (avail) {
      int n = stream->readBytes(respBuf + total, min((int)avail, respSize - 1 - total));
      total += n;
      lastData = millis();
    } else {
      if (millis() - lastData > (uint32_t)timeoutMs) break;
      if (!http.connected()) break;
      delay(5);
    }
  }
  respBuf[total] = '\0';
  *respLen = total;
  http.end();
  return true;
}

}  // namespace calc
