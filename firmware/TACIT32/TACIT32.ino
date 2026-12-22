/*
 * TACIT-32 - ESP32 + ESP RainMaker + SSD1306 OLED + DHT11
 * Works with Arduino-ESP32 core 2.0.x and 3.2+
 *
 * BOOT button: short press = next page, hold 3 s = Wi-Fi reset, hold 10 s = factory reset
 * Setup: the QR code appears on the OLED and on the Serial Monitor (115200)
 *
 * ARDUINO IDE SETTINGS
 *   Board            : ESP32 Dev Module
 *   Partition Scheme : "RainMaker 4MB No OTA"  (most room for the sketch)
 *   Core Debug Level : None
 *   Erase All Flash  : Enabled for the FIRST upload after changing the scheme
 *   Wi-Fi            : 2.4 GHz only
 *   Phone            : Bluetooth ON + Location/Nearby-devices permission
 *   Delete the AppInsights.h tab if you have it (not used any more).
 */

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#include <esp_wifi.h>
#include "qrcode.h"          // built into the ESP32 core
#include <time.h>
#include <math.h>
#include <string.h>

// ===================== PROVISIONING ======================
// Name + PoP must be 15 characters or less, or the QR will not fit the OLED
#if CONFIG_IDF_TARGET_ESP32
static const char *service_name = "PROV_AH";
static const char *transport    = "ble";
#else
static const char *service_name = "PROV";
static const char *transport    = "softap";
#endif
static const char *pop = "abcd1234";

// ===================== USER SETTINGS =====================
#define RELAY_ACTIVE_LOW   false
#define BOOT_TITLE         "TACIT-32"
#define DEFAULT_THRESHOLD  30
#define FAN_HYSTERESIS     2
#define ALARM_TEMP         40.0f
#define PAGE_HOLD_MS       5000
#define DIM_AFTER_MS       60000UL
#define TOAST_DURATION     2000
#define HIST_LEN           32
#define GRAPH_MS           10000UL
#define AST_OFFSET         (3 * 3600)   // Arab Standard Time, UTC+3, no daylight saving

// ========================= PINS ==========================
#if CONFIG_IDF_TARGET_ESP32C3
static const int gpio_0 = 9, gpio_redLed = 7, gpio_greenLed = 8, gpio_fan = 10;
#define OLED_SDA   4
#define OLED_SCL   5
#define DHT_PIN    3
#define BUZZER_PIN 6
#else
static const int gpio_0 = 0, gpio_redLed = 16, gpio_greenLed = 13, gpio_fan = 14;
#define OLED_SDA   21
#define OLED_SCL   22
#define DHT_PIN    4
#define BUZZER_PIN 27
#endif

#define OLED_ADDR  0x3C
#define SCREEN_W   128
#define SCREEN_H   64
#define QR_MODULES 29        // QR version 3: the largest that fits at 2 px per module

// ========================= STATE =========================
enum { R_RED, R_GREEN, R_FAN, R_COUNT };

struct Relay {
    const char *name;
    const char *label;
    int         pin;
    bool        state;
    Switch     *dev;
};

Relay relays[R_COUNT] = {
    { "Red Light",   "RED",   gpio_redLed,   false, NULL },
    { "Green Light", "GREEN", gpio_greenLed, false, NULL },
    { "Fan",         "FAN",   gpio_fan,      false, NULL },
};

static Switch            *autoFanDev = NULL;
static TemperatureSensor *tempDev    = NULL;
static Device            *humDev     = NULL;

bool autoFan      = false;
int  fanThreshold = DEFAULT_THRESHOLD;

DHT dht(DHT_PIN, DHT11);
float   temperature = NAN, humidity = NAN, dispT = 0, dispH = 0;
bool    sensorOk = false, alarmActive = false;
uint8_t sensorFails = 0;
float   hist[HIST_LEN];
uint8_t histCount = 0;
float    minT = 100, maxT = -100;   // since power-on
uint32_t fanMs = 0;                 // total fan running time

Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);
bool oledOk = false;

enum { PAGE_HOME, PAGE_DEVICES, PAGE_CLOCK, PAGE_GRAPH, PAGE_INSIGHTS, PAGE_STATUS, PAGE_COUNT };
uint8_t  curPage = PAGE_HOME, nextPage = PAGE_HOME;
bool     transitioning = false;
uint32_t transStart = 0, pageSince = 0, holdMs = PAGE_HOLD_MS;
const uint16_t TRANS_MS = 350, FRAME_MS = 40;

enum { PS_WAIT, PS_CONNECTING, PS_FAILED, PS_OK };

volatile bool provisioning = false;
volatile bool wifiJustConnected = false;
volatile bool provFailed = false;
volatile uint8_t provStage = PS_WAIT;

float    fanAngle = 0;
bool     dimmed = false;
volatile uint32_t lastActivity = 0;
char     toastText[22];
uint32_t toastStart = 0;
volatile bool toastActive = false;
static portMUX_TYPE toastMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool buzzerOn = false;
volatile uint32_t buzzerOffAt = 0;
bool     btnDown = false;
uint32_t btnStart = 0;

bool wifiOnline = false;
int  wifiRssi = 0;
char wifiSsid[20] = "";

uint8_t qrBits[QR_MODULES][QR_MODULES];
int     qrSize = 0;

// ======================== HELPERS ========================
float easeInOut(float t) { return t < 0.5f ? 2 * t * t : 1 - (2 - 2 * t) * (2 - 2 * t) / 2; }
float easeOut(float t)   { return 1 - (1 - t) * (1 - t); }
float easeIn(float t)    { return t * t; }

void txt(int x, int y, const char *s, uint8_t size = 1, uint16_t col = SSD1306_WHITE)
{
    oled.setTextSize(size);
    oled.setTextColor(col);
    oled.setCursor(x, y);
    oled.print(s);
}

void txtC(int xo, int y, const char *s, uint8_t size = 1)
{
    txt(xo + (SCREEN_W - (int)strlen(s) * 6 * size) / 2, y, s, size);
}

void drawBar(int x, int y, int w, int h, float frac)
{
    frac = constrain(frac, 0.0f, 1.0f);
    oled.drawRect(x, y, w, h, SSD1306_WHITE);
    oled.fillRect(x + 1, y + 1, (int)((w - 2) * frac), h - 2, SSD1306_WHITE);
}

void applyOutput(int pin, bool on)
{
    digitalWrite(pin, (on ^ RELAY_ACTIVE_LOW) ? HIGH : LOW);
}

void wake() { lastActivity = millis(); }

void beep(uint16_t ms)
{
    digitalWrite(BUZZER_PIN, HIGH);
    buzzerOffAt = millis() + ms;
    buzzerOn = true;
}

void updateBuzzer()
{
    if (buzzerOn && (int32_t)(millis() - buzzerOffAt) >= 0) {
        digitalWrite(BUZZER_PIN, LOW);
        buzzerOn = false;
    }
}

// Safe to call from any task
void showToast(const char *text)
{
    portENTER_CRITICAL(&toastMux);
    strncpy(toastText, text, sizeof(toastText) - 1);
    toastText[sizeof(toastText) - 1] = 0;
    toastStart = millis();
    toastActive = true;
    portEXIT_CRITICAL(&toastMux);
    wake();
}

void showToastState(const char *name, bool on)
{
    char b[22];
    snprintf(b, sizeof(b), "%s %s", name, on ? "ON" : "OFF");
    showToast(b);
}

void updateWifiInfo()
{
    static uint32_t last = 0;
    if (millis() - last < 1000) return;
    last = millis();
    wifiOnline = (WiFi.status() == WL_CONNECTED);
    wifiSsid[0] = 0;
    if (!wifiOnline) return;
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        wifiRssi = ap.rssi;
        snprintf(wifiSsid, sizeof(wifiSsid), "%.17s", (const char *)ap.ssid);
    } else {
        wifiRssi = WiFi.RSSI();
    }
}

// ===================== RELAY CONTROL =====================
void setRelay(int i, bool on, bool report)
{
    relays[i].state = on;
    applyOutput(relays[i].pin, on);
    if (report && relays[i].dev) {
        relays[i].dev->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, on);
    }
    Serial.printf("OUT,%lu,%s,%d\n", millis(), relays[i].label, on);
    showToastState(relays[i].name, on);
    beep(30);
}

void autoFanTick()
{
    if (!autoFan || !sensorOk) return;
    bool want = relays[R_FAN].state;
    if (temperature >= fanThreshold)                       want = true;
    else if (temperature <= fanThreshold - FAN_HYSTERESIS) want = false;
    if (want != relays[R_FAN].state) setRelay(R_FAN, want, true);
}

// ======================== SENSOR =========================
void readSensor()
{
    static uint32_t lastRead = 0, lastHist = 0, lastReport = 0;
    static bool reportedOnce = false;
    if (millis() - lastRead < 2500) return;
    lastRead = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
        if (sensorFails < 3 && ++sensorFails == 3) sensorOk = false;
        return;
    }
    sensorFails = 0;
    sensorOk = true;
    temperature = t;
    humidity = h;
    minT = min(minT, t);
    maxT = max(maxT, t);
    static uint32_t lastLog = 0;
    if (millis() - lastLog >= GRAPH_MS) {          // CSV line for tools/analyze.py
        lastLog = millis();
        Serial.printf("DATA,%lu,%.1f,%.0f,%d,%d,%d,%u\n", lastLog, t, h, relays[R_FAN].state,
                      autoFan, fanThreshold, (unsigned)ESP.getFreeHeap());
    }

    if (histCount == 0 || millis() - lastHist >= GRAPH_MS) {
        lastHist = millis();
        if (histCount == HIST_LEN) {
            memmove(hist, hist + 1, (HIST_LEN - 1) * sizeof(float));
            histCount--;
        }
        hist[histCount++] = t;
    }

    if (t >= ALARM_TEMP && !alarmActive) {
        alarmActive = true;
        char b[22];
        snprintf(b, sizeof(b), "HIGH TEMP %.1fC!", t);
        showToast(b);
        beep(500);
    } else if (t < ALARM_TEMP - 3) {
        alarmActive = false;
    }

    if (WiFi.status() == WL_CONNECTED && (!reportedOnce || millis() - lastReport >= 30000)) {
        reportedOnce = true;
        lastReport = millis();
        if (tempDev) tempDev->updateAndReportParam(ESP_RMAKER_DEF_TEMPERATURE_NAME, temperature);
        if (humDev)  humDev->updateAndReportParam("Humidity", humidity);
    }
}

const char *comfortText()
{
    if (temperature < 17) return "COLD";
    if (temperature < 23) return "COOL";
    if (temperature <= 27) return "COMFORTABLE";
    if (temperature <= 31) return "WARM";
    return "HOT";
}

// ======================= QR CODE =========================
static void storeQR(esp_qrcode_handle_t qr)
{
    int n = esp_qrcode_get_size(qr);
    if (n > QR_MODULES) return;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) qrBits[y][x] = esp_qrcode_get_module(qr, x, y);
    qrSize = n;
}

// Do NOT add more fields: this payload is exactly 53 bytes, the limit for version 3
void buildQR()
{
    char payload[80];
    snprintf(payload, sizeof(payload), "{\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"%s\"}",
             service_name, pop, transport);
    esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
    cfg.display_func = storeQR;
    cfg.max_qrcode_version = 3;
    cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
    if (esp_qrcode_generate(&cfg, payload) != ESP_OK)
        Serial.println("OLED QR too long: shorten service_name or pop");
}

void pageProvision()
{
    if (qrSize) {
        oled.fillRect(0, 0, 64, 64, SSD1306_WHITE);   // white background + border
        int off = (64 - qrSize * 2) / 2;
        for (int y = 0; y < qrSize; y++)
            for (int x = 0; x < qrSize; x++)
                if (qrBits[y][x]) oled.fillRect(off + x * 2, off + y * 2, 2, 2, SSD1306_BLACK);
    }

    // Max 10 characters fit next to the QR
    const char *l1 = "SCAN IN", *l2 = "RainMaker";
    switch (provStage) {
    case PS_CONNECTING: l1 = "Connecting"; l2 = "WiFi...";   break;
    case PS_FAILED:     l1 = "Hold BOOT";  l2 = "3s: retry"; break;
    case PS_OK:         l1 = "Connected!"; l2 = "Adding..."; break;
    default: break;
    }
    txt(68, 2, l1);
    txt(68, 12, l2);
    txt(68, 30, service_name);
    txt(68, 44, "PoP:");
    txt(68, 54, pop);
}

// ========================= PAGES =========================
void drawWifi(int x, int y)
{
    if (!wifiOnline) {
        if ((millis() / 500) % 2) {
            oled.drawLine(x, y + 1, x + 6, y + 7, SSD1306_WHITE);
            oled.drawLine(x + 6, y + 1, x, y + 7, SSD1306_WHITE);
        }
        return;
    }
    int r = wifiRssi;
    int b = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : r > -85 ? 1 : 0;
    for (int i = 0; i < 4; i++) {
        int h = 2 + i * 2;
        if (i < b) oled.fillRect(x + i * 3, y + 8 - h, 2, h, SSD1306_WHITE);
        else       oled.drawFastHLine(x + i * 3, y + 7, 2, SSD1306_WHITE);
    }
}

void drawHeader(const char *title, int xo)
{
    txt(xo + 2, 1, title);
    drawWifi(xo + 112, 1);
    oled.drawFastHLine(xo, 10, SCREEN_W, SSD1306_WHITE);
}

void drawHouse(int cx, int cy, int s)
{
    oled.drawLine(cx - s, cy, cx, cy - s, SSD1306_WHITE);
    oled.drawLine(cx, cy - s, cx + s, cy, SSD1306_WHITE);
    int bh = (s * 9) / 10, dw = (s * 4) / 10, dh = (s * 55) / 100;
    oled.drawRect(cx - (s * 7) / 10, cy, (s * 14) / 10, bh, SSD1306_WHITE);
    oled.drawRect(cx - dw / 2, cy + bh - dh, dw, dh, SSD1306_WHITE);
}

void drawBulb(int cx, int cy, bool on)
{
    if (on) {
        oled.fillCircle(cx, cy, 6, SSD1306_WHITE);
        int r = 9 + (((millis() / 200) % 5) > 2 ? 2 : 0);
        for (int k = 0; k < 5; k++) {
            float a = (-180 + k * 45) * DEG_TO_RAD;
            oled.drawLine(cx + cosf(a) * 9, cy + sinf(a) * 9,
                          cx + cosf(a) * r, cy + sinf(a) * r, SSD1306_WHITE);
        }
    } else {
        oled.drawCircle(cx, cy, 6, SSD1306_WHITE);
    }
    oled.fillRect(cx - 3, cy + 7, 7, 2, SSD1306_WHITE);
    oled.fillRect(cx - 2, cy + 10, 5, 2, SSD1306_WHITE);
}

void drawFan(int cx, int cy)
{
    oled.drawCircle(cx, cy, 11, SSD1306_WHITE);
    for (int k = 0; k < 3; k++) {
        float a = fanAngle + k * TWO_PI / 3;
        oled.fillTriangle(cx, cy,
                          cx + cosf(a - 0.5f) * 9, cy + sinf(a - 0.5f) * 9,
                          cx + cosf(a + 0.5f) * 9, cy + sinf(a + 0.5f) * 9, SSD1306_WHITE);
    }
    oled.fillCircle(cx, cy, 1, SSD1306_BLACK);
}

void pageHome(int xo)
{
    drawHeader(sensorOk ? comfortText() : BOOT_TITLE, xo);
    txt(xo + 6, 14, "TEMP");
    txt(xo + 70, 14, "HUMID");
    oled.drawFastVLine(xo + 64, 14, 40, SSD1306_WHITE);
    if (!sensorOk) {
        txt(xo + 6, 24, "--", 3);
        txt(xo + 70, 24, "--", 3);
        txtC(xo, 52, "Sensor not found");
        return;
    }
    char b[8];
    snprintf(b, sizeof(b), "%2d", (int)roundf(dispT));
    txt(xo + 6, 24, b, 3);
    oled.drawCircle(xo + 45, 27, 2, SSD1306_WHITE);
    txt(xo + 49, 24, "C", 2);
    snprintf(b, sizeof(b), "%2d", constrain((int)roundf(dispH), 0, 99));
    txt(xo + 70, 24, b, 3);
    txt(xo + 108, 24, "%", 2);
    drawBar(xo + 6, 52, 52, 5, dispT / 50.0f);
    drawBar(xo + 70, 52, 52, 5, dispH / 100.0f);
}

void pageDevices(int xo)
{
    drawHeader("DEVICES", xo);
    for (int i = 0; i < R_COUNT; i++) {
        int x = xo + 2 + i * 42, cx = x + 20;
        bool on = relays[i].state;
        oled.drawRoundRect(x, 12, 40, 47, 5, SSD1306_WHITE);
        if (on) oled.drawRoundRect(x + 1, 13, 38, 45, 4, SSD1306_WHITE);
        if (i == R_FAN) drawFan(cx, 27);
        else            drawBulb(cx, 27, on);
        txt(cx - (int)strlen(relays[i].label) * 3, 40, relays[i].label);
        if (on) {
            oled.fillRoundRect(x + 8, 48, 24, 10, 2, SSD1306_WHITE);
            txt(cx - 6, 49, "ON", 1, SSD1306_BLACK);
        } else {
            txt(cx - 9, 49, "OFF");
        }
        if (i == R_FAN && autoFan) txt(x + 31, 14, "A");
    }
}

void pageClock(int xo)
{
    drawHeader("CLOCK  UTC+3", xo);
    time_t now = time(nullptr);          // UTC from the internet
    if (now < 1700000000) {
        txtC(xo, 24, "Syncing time...");
        txtC(xo, 40, "Check Wi-Fi");
        return;
    }
    struct tm t;
    now += AST_OFFSET;
    gmtime_r(&now, &t);
    char b[24];
    snprintf(b, sizeof(b), "%02d%c%02d", t.tm_hour, (millis() % 1000) < 600 ? ':' : ' ', t.tm_min);
    txt(xo + 14, 18, b, 3);
    snprintf(b, sizeof(b), "%02d", t.tm_sec);
    txt(xo + 108, 32, b);
    strftime(b, sizeof(b), "%a %d %b %Y", &t);
    txtC(xo, 44, b);
    drawBar(xo + 14, 53, 100, 5, t.tm_sec / 59.0f);
}

void pageGraph(int xo)
{
    drawHeader("TEMP TREND", xo);
    oled.drawRect(xo + 2, 13, 98, 45, SSD1306_WHITE);
    if (histCount < 2) {
        txt(xo + 14, 32, "Collecting...");
        return;
    }
    float mn = hist[0], mx = hist[0];
    for (int i = 1; i < histCount; i++) {
        mn = min(mn, hist[i]);
        mx = max(mx, hist[i]);
    }
    float lo = mn - 1.5f, hi = mx + 1.5f;
    int px = 0, py = 0;
    for (int i = 0; i < histCount; i++) {
        int x = xo + 96 - (histCount - 1 - i) * 3;
        int y = 56 - (int)((hist[i] - lo) / (hi - lo) * 41);
        if (i > 0) oled.drawLine(px, py, x, y, SSD1306_WHITE);
        for (int yy = y + 2; yy < 56; yy += 3) oled.drawPixel(x, yy, SSD1306_WHITE);
        px = x; py = y;
    }
    oled.fillCircle(px, py, 1 + ((millis() / 300) % 2), SSD1306_WHITE);
    char b[8];
    txt(xo + 104, 14, "MAX");
    snprintf(b, sizeof(b), "%d", (int)roundf(mx));
    txt(xo + 104, 24, b);
    txt(xo + 104, 36, "MIN");
    snprintf(b, sizeof(b), "%d", (int)roundf(mn));
    txt(xo + 104, 46, b);
}

void pageInsights(int xo)
{
    drawHeader("CLIMATE INSIGHTS", xo);
    if (!sensorOk) {
        txtC(xo, 30, "Sensor not found");
        return;
    }
    char b[24];
    float feels = dht.computeHeatIndex(temperature, humidity, false);
    float g = logf(max(humidity, 1.0f) / 100.0f) + 17.62f * temperature / (243.12f + temperature);
    float dew = 243.12f * g / (17.62f - g);      // Magnus formula
    snprintf(b, sizeof(b), "Feels like %dC", (int)roundf(feels));
    txt(xo + 2, 14, b);
    snprintf(b, sizeof(b), "Dew point  %dC", (int)roundf(dew));
    txt(xo + 2, 25, b);
    snprintf(b, sizeof(b), "Min/Max %d/%dC", (int)roundf(minT), (int)roundf(maxT));
    txt(xo + 2, 36, b);
    snprintf(b, sizeof(b), "Fan ran %lu min", (unsigned long)(fanMs / 60000));
    txt(xo + 2, 47, b);

    // Face: happy when comfortable, flat or sad when warmer
    int cx = xo + 114, cy = 32;
    oled.drawCircle(cx, cy, 11, SSD1306_WHITE);
    oled.fillRect(cx - 5, cy - 4, 2, 3, SSD1306_WHITE);
    oled.fillRect(cx + 4, cy - 4, 2, 3, SSD1306_WHITE);
    int curve = feels <= 28 ? 3 : feels <= 32 ? 0 : -3;
    oled.drawLine(cx - 5, cy + 4, cx, cy + 4 + curve, SSD1306_WHITE);
    oled.drawLine(cx, cy + 4 + curve, cx + 5, cy + 4, SSD1306_WHITE);
}

void pageStatus(int xo)
{
    drawHeader("STATUS", xo);
    char b[32];
    if (wifiOnline) snprintf(b, sizeof(b), "AP:%.17s", wifiSsid);
    else            snprintf(b, sizeof(b), "WiFi: offline");
    txt(xo + 2, 13, b);
    if (wifiOnline) snprintf(b, sizeof(b), "Signal: %d dBm", wifiRssi);
    else            snprintf(b, sizeof(b), "Signal: --");
    txt(xo + 2, 22, b);
    uint32_t s = millis() / 1000;
    snprintf(b, sizeof(b), "Uptime: %02lu:%02lu:%02lu",
             (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60), (unsigned long)(s % 60));
    txt(xo + 2, 31, b);
    snprintf(b, sizeof(b), "Auto fan: %s (%dC)", autoFan ? "ON" : "OFF", fanThreshold);
    txt(xo + 2, 40, b);
    snprintf(b, sizeof(b), "Free heap: %u KB", (unsigned)(ESP.getFreeHeap() / 1024));
    txt(xo + 2, 49, b);
}

void drawPage(uint8_t p, int xo)
{
    switch (p) {
    case PAGE_HOME:    pageHome(xo);    break;
    case PAGE_DEVICES: pageDevices(xo); break;
    case PAGE_CLOCK:   pageClock(xo);   break;
    case PAGE_GRAPH:   pageGraph(xo);   break;
    case PAGE_INSIGHTS: pageInsights(xo); break;
    case PAGE_STATUS:  pageStatus(xo);  break;
    }
}

void drawPageDots()
{
    uint8_t active = transitioning ? nextPage : curPage;
    for (int i = 0; i < PAGE_COUNT; i++) {
        int x = SCREEN_W / 2 - (PAGE_COUNT - 1) * 4 + i * 8;
        if (i == active) oled.fillRect(x - 2, 61, 5, 3, SSD1306_WHITE);
        else             oled.drawPixel(x, 62, SSD1306_WHITE);
    }
}

void drawToast()
{
    char     local[22];
    uint32_t start;
    bool     active;
    portENTER_CRITICAL(&toastMux);
    active = toastActive;
    start  = toastStart;
    memcpy(local, toastText, sizeof(local));
    portEXIT_CRITICAL(&toastMux);
    if (!active) return;

    uint32_t el = millis() - start;
    const uint32_t slide = 250;
    if (el >= TOAST_DURATION) { toastActive = false; return; }
    int y = 0;
    if (el < slide)                       y = -15 + (int)(easeOut(el / (float)slide) * 15);
    else if (el > TOAST_DURATION - slide) y = -(int)(easeIn((el - (TOAST_DURATION - slide)) / (float)slide) * 15);
    oled.fillRect(0, y, SCREEN_W, 16, SSD1306_BLACK);
    oled.fillRoundRect(0, y, SCREEN_W, 15, 4, SSD1306_WHITE);
    txt((SCREEN_W - (int)strlen(local) * 6) / 2, y + 4, local, 1, SSD1306_BLACK);
}

void drawHoldHint()
{
    if (!btnDown) return;
    uint32_t held = millis() - btnStart;
    if (held < 3000) return;
    oled.fillRect(0, 22, SCREEN_W, 20, SSD1306_BLACK);
    oled.drawRect(0, 22, SCREEN_W, 20, SSD1306_WHITE);
    txtC(0, 28, held >= 10000 ? "FACTORY RESET" : "Wi-Fi RESET");
}

void gotoPage(uint8_t p)
{
    if (transitioning || p == curPage) return;
    nextPage = p;
    transitioning = true;
    transStart = millis();
}

void renderFrame()
{
    if (!oledOk) return;
    if (sensorOk) {
        dispT += (temperature - dispT) * 0.12f;
        dispH += (humidity - dispH) * 0.12f;
    }
    if (relays[R_FAN].state) {
        fanAngle += 0.6f;
        if (fanAngle >= TWO_PI) fanAngle -= TWO_PI;
    }

    oled.clearDisplay();
    if (provisioning) {
        pageProvision();
    } else if (transitioning) {
        float t = (millis() - transStart) / (float)TRANS_MS;
        if (t >= 1.0f) {
            curPage = nextPage;
            transitioning = false;
            pageSince = millis();
            drawPage(curPage, 0);
        } else {
            int off = (int)(easeInOut(t) * SCREEN_W);
            drawPage(curPage, -off);
            drawPage(nextPage, SCREEN_W - off);
        }
        drawPageDots();
    } else {
        drawPage(curPage, 0);
        drawPageDots();
    }
    if (!provisioning) drawToast();      // never cover the QR code
    drawHoldHint();

    // Low brightness during setup helps the phone camera
    bool wantDim = provisioning || (millis() - lastActivity > DIM_AFTER_MS);
    if (wantDim != dimmed) {
        oled.dim(wantDim);
        dimmed = wantDim;
    }
    oled.display();
}

// ===================== BOOT ANIMATION ====================
void bootAnimation()
{
    for (int f = 0; f <= 24; f++) {
        oled.clearDisplay();
        int s = 2 + (int)(easeOut(f / 24.0f) * 11);
        int r = f * 3;
        if (r > s + 6 && r < 70) oled.drawCircle(64, 20, r, SSD1306_WHITE);
        drawHouse(64, 20, s);
        oled.display();
        delay(25);
    }
    int n = min((int)strlen(BOOT_TITLE), 10);
    for (int i = 1; i <= n; i++) {
        char b[16] = {0};
        strncpy(b, BOOT_TITLE, i);
        oled.fillRect(0, 34, SCREEN_W, 16, SSD1306_BLACK);
        txtC(0, 34, b, 2);
        oled.display();
        delay(70);
    }
    delay(300);
}

// ======================== BUTTON =========================
void handleButton()
{
    bool pressed = (digitalRead(gpio_0) == LOW);
    uint32_t now = millis();
    if (pressed && !btnDown) {
        btnDown = true;
        btnStart = now;
        wake();
    } else if (!pressed && btnDown) {
        btnDown = false;
        uint32_t held = now - btnStart;
        if (held < 50) return;
        if (held >= 10000) {
            Serial.println("Factory reset");
            RMakerFactoryReset(2);
        } else if (held >= 3000) {
            Serial.println("Wi-Fi reset");
            RMakerWiFiReset(2);
        } else if (!provisioning) {
            holdMs = 15000;
            gotoPage((curPage + 1) % PAGE_COUNT);
            beep(15);
        }
    }
}

// ======================= RAINMAKER =======================
// Runs in a separate task: only set flags here, never draw
void sysProvEvent(arduino_event_t *sys_event)
{
    switch (sys_event->event_id) {
    case ARDUINO_EVENT_PROV_START:
        provStage = PS_WAIT;
        provisioning = true;
        Serial.printf("\nProvisioning: name \"%s\", PoP \"%s\", %s\n", service_name, pop, transport);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        WiFiProv.printQR(service_name, pop, transport);
#else
        printQR(service_name, pop, transport);
#endif
        break;
    case ARDUINO_EVENT_PROV_INIT:
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        WiFiProv.disableAutoStop(10000);
#else
        wifi_prov_mgr_disable_auto_stop(10000);
#endif
        break;
    case ARDUINO_EVENT_PROV_CRED_RECV:
        provStage = PS_CONNECTING;
        break;
    case ARDUINO_EVENT_PROV_CRED_SUCCESS:
        provStage = PS_OK;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        WiFiProv.endProvision();
#else
        wifi_prov_mgr_stop_provisioning();
#endif
        break;
    case ARDUINO_EVENT_PROV_CRED_FAIL:
        provStage = PS_FAILED;
        provFailed = true;
        break;
    case ARDUINO_EVENT_PROV_END:
        provisioning = false;
        break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
        provisioning = false;
        wifiJustConnected = true;
        break;
    default:;
    }
}

void write_callback(Device *device, Param *param, const param_val_t val,
                    void *priv_data, write_ctx_t *ctx)
{
    const char *device_name = device->getDeviceName();
    const char *param_name  = param->getParamName();

    if (strcmp(param_name, ESP_RMAKER_DEF_POWER_NAME) == 0) {
        bool on = val.val.b;
        if (strcmp(device_name, "Auto Fan") == 0) {
            autoFan = on;
            showToastState("Auto Fan", on);
            beep(30);
            param->updateAndReport(val);
            return;
        }
        for (int i = 0; i < R_COUNT; i++) {
            if (strcmp(device_name, relays[i].name) != 0) continue;
            // A manual fan command cancels auto mode
            if (i == R_FAN && autoFan) {
                autoFan = false;
                autoFanDev->updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
            }
            setRelay(i, on, false);
            param->updateAndReport(val);
            return;
        }
    } else if (strcmp(param_name, "Threshold") == 0) {
        fanThreshold = val.val.i;
        param->updateAndReport(val);
    }
}

// ========================= SETUP =========================
void setup()
{
    Serial.begin(115200);
    pinMode(gpio_0, INPUT_PULLUP);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    for (int i = 0; i < R_COUNT; i++) {
        applyOutput(relays[i].pin, false);   // set OFF level first: no relay click at boot
        pinMode(relays[i].pin, OUTPUT);
        applyOutput(relays[i].pin, false);
    }

    Wire.begin(OLED_SDA, OLED_SCL);
    oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
    if (oledOk) {
        oled.setTextWrap(false);
        bootAnimation();
    } else {
        Serial.println("OLED not found at 0x3C");
    }

    buildQR();
    dht.begin();

    Node my_node;
    my_node = RMaker.initNode("Smart Home Node");

    for (int i = 0; i < R_COUNT; i++) {
        relays[i].dev = new Switch(relays[i].name, (void *)&relays[i].pin, false);
        relays[i].dev->addCb(write_callback);
        my_node.addDevice(*relays[i].dev);
    }

    autoFanDev = new Switch("Auto Fan", NULL, false);
    Param thr("Threshold", "my.param.threshold", value(fanThreshold),
              PROP_FLAG_READ | PROP_FLAG_WRITE);
    thr.addBounds(value(15), value(50), value(1));
    thr.addUIType(ESP_RMAKER_UI_SLIDER);
    autoFanDev->addParam(thr);
    autoFanDev->addCb(write_callback);
    my_node.addDevice(*autoFanDev);

    tempDev = new TemperatureSensor("Temperature");
    my_node.addDevice(*tempDev);

    humDev = new Device("Humidity", "my.device.humidity");
    Param humParam("Humidity", "my.param.humidity", value(0.0f), PROP_FLAG_READ);
    humParam.addUIType(ESP_RMAKER_UI_TEXT);
    humDev->addParam(humParam);
    humDev->assignPrimaryParam(humDev->getParamByName("Humidity"));
    my_node.addDevice(*humDev);

    RMaker.enableTZService();
    RMaker.enableSchedule();
    RMaker.enableScenes();
    RMaker.enableSystemService(SYSTEM_SERV_FLAGS_ALL, 2, 2, 2);

    RMaker.start();
    WiFi.onEvent(sysProvEvent);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
#if CONFIG_IDF_TARGET_ESP32
    WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, NETWORK_PROV_SCHEME_HANDLER_FREE_BTDM,
                            NETWORK_PROV_SECURITY_1, pop, service_name);
#else
    WiFiProv.beginProvision(NETWORK_PROV_SCHEME_SOFTAP, NETWORK_PROV_SCHEME_HANDLER_NONE,
                            NETWORK_PROV_SECURITY_1, pop, service_name);
#endif
#else
#if CONFIG_IDF_TARGET_ESP32
    WiFiProv.beginProvision(WIFI_PROV_SCHEME_BLE, WIFI_PROV_SCHEME_HANDLER_FREE_BTDM,
                            WIFI_PROV_SECURITY_1, pop, service_name);
#else
    WiFiProv.beginProvision(WIFI_PROV_SCHEME_SOFTAP, WIFI_PROV_SCHEME_HANDLER_NONE,
                            WIFI_PROV_SECURITY_1, pop, service_name);
#endif
#endif

    pageSince = lastActivity = millis();
}

// ========================== LOOP =========================
void loop()
{
    static uint32_t lastFrame = 0, lastTick = 0;
    uint32_t tick = millis();
    if (relays[R_FAN].state) fanMs += tick - lastTick;
    lastTick = tick;

    handleButton();
    readSensor();
    autoFanTick();
    updateBuzzer();
    updateWifiInfo();

    if (wifiJustConnected) {
        wifiJustConnected = false;
        showToast("WiFi connected");
        beep(60);
    }
    if (provFailed) {
        provFailed = false;
        Serial.println("Wi-Fi setup failed. Check password and 2.4 GHz, hold BOOT 3 s, retry.");
        beep(500);
    }

    if (!transitioning && !provisioning && millis() - pageSince > holdMs) {
        holdMs = PAGE_HOLD_MS;
        gotoPage((curPage + 1) % PAGE_COUNT);
    }

    if (millis() - lastFrame >= FRAME_MS) {
        lastFrame = millis();
        renderFrame();
    }
    delay(5);
}
