#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include <LovyanGFX.hpp>

// =================================
// BRO AI 2 - Version 0.6 (Update uebers WLAN)
// Board: Freenove ESP32-S3 Display 2,8" mit Touch, hochkant 240 x 320
// USB-Kabel unten, Mikrofon oben (laeuft auch auf dem Board ohne Touch, dann nur mit Knopf)
//
// Bedienung Touch:
//   nach links wischen  = naechster Bildschirm: Gesicht -> Uhr -> Wetter -> Kalender -> Einstellungen
//   nach rechts wischen = vorheriger Bildschirm
//   aufs Gesicht tippen = BRO freut sich (nachts: kurz aufwachen)
// Bedienung BOOT-Knopf (hinten, neben USB-C):
//   kurz  = eine Ebene zurueck (App -> Menue -> Gesicht; am Gesicht: Menue), lang = Gesicht
//   6 Sekunden halten = WLAN-Daten loeschen und neu einrichten
// (RESET startet den BRO neu)
//
// NEU in 0.6:
//   - 2.0.1: Menue ging sofort wieder zu (Fehler in 2.0)
//   - 2.0: App-Menue: Gesicht antippen = Menue mit Apps (Uhr, Wetter, Kalender, PC-Info,
//          Einstellungen), "<" oben links = zurueck. Wischen ist frei (fuer spaeter).
//          Neu: PC-Info (CPU, RAM, Festplatte, Laptop-Akku, Netz) von BRO AI Connect ab 0.5
//   - 1.6: Erkennung "kein Akku" an echten Messwerten eingestellt
//   - 1.5: ohne Akku kein Akku-Symbol mehr (Spannung schwankt dann stark), Messwerte unter "Verbindung"
//   - 1.4: Ueberschrift links (Gesicht: "BRO AI 2", sonst Uhr, Ort, Kalender ...), Akku ueberall
//   - 1.3: Blitz auch am Handy-Ladegeraet (Spannung faellt 15 Minuten lang nicht = Strom dran)
//   - 1.2: Blitz beim Laden zuverlaessiger (USB am Laptop erkennen, Spannungssprung)
//   - 1.1: Akku-Anzeige oben (Symbol), Prozent in den Einstellungen
//   - 1.0: Smart Work Timer wie beim kleinen BRO: sucht dich (look), schlaeft (sleep),
//          Pause-Erinnerung (angry), "Da bist du ja wieder!" (break), Arbeitszeit auf der Uhr
//   - 0.9: Farben einstellbar: Augen und Akzente getrennt (Tuerkis, Orange, Weiss)
//   - 0.8: Optik-Update: glatte Schriften (Inter), glatte Formen, Wisch-Animation
//   - 0.7: Einstellungen mit Helligkeit (tagsueber / nachts) und Untermenue "Verbindung"
//   - 0.6.2: nachts bleibt BRO wach, solange der Laptop benutzt wird (etwas dunkler)
//   - Update uebers WLAN, ohne USB-Kabel: ueber BRO AI Connect (Rechtsklick > Nach Updates
//     suchen) oder im Browser: http://bro-ai-2.local/update -> "Update erlauben" -> auf BRO
//     "Ja" tippen -> .bin-Datei hochladen. Danach startet BRO neu und sagt "Update fertig".
//
// NEU in 0.5:
//   - Kein WLAN-Passwort mehr im Code! Beim ersten Start oeffnet BRO ein eigenes WLAN
//     "BRO-AI-2-Setup". Handy damit verbinden, Seite oeffnet sich (sonst 192.168.4.1),
//     WLAN + Passwort + Stadt eintragen. Das bleibt nur auf BRO gespeichert.
//   - Im Heimnetz heisst BRO jetzt  http://bro-ai-2.local  (Testseite im Browser)
//   - Laptop koppeln: Anfrage kommt, auf BRO "Ja" tippen. Oben rechts zeigt ein
//     Laptop-Symbol: gruen = verbunden, grau = gekoppelt, aber gerade nicht da
//
// Arduino IDE:
//   Bibliothek "LovyanGFX" (von lovyan03) ueber den Bibliotheksverwalter installieren
//   Board: "ESP32S3 Dev Module"
//   Flash Size: 16MB, PSRAM: "OPI PSRAM", USB CDC On Boot: "Enabled"
//   NEU: Partition Scheme: "16M Flash (3MB APP/9.9MB FATFS)"  (sonst ist der Code zu gross)
// =================================

const char* FW_VERSION = "2.0.1";
const char* HOSTNAME = "bro-ai-2";          // im Netz: bro-ai-2.local
const char* SETUP_AP = "BRO-AI-2-Setup";    // eigenes WLAN zum Einrichten
// WLAN, Passwort und Stadt werden auf BRO gespeichert (nicht mehr hier im Code)

// Zeitzone Deutschland inkl. Sommer-/Winterzeit
const char* TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";

const int BTN_PIN = 0;               // BOOT-Knopf
const int BAT_PIN = 9;               // 1.1: Akkuspannung (auf dem Board ueber Spannungsteiler 1:2)
int brightDay = 200;                 // Helligkeit tagsueber (0-255), in den Einstellungen aenderbar
const int BRIGHT_NIGHT = 25;         // Helligkeit nachts
int brightLate = 70;                 // nachts, wenn der Laptop benutzt wird (auch aenderbar)
const int NIGHT_FROM = 22, NIGHT_TO = 7;   // nachts schlaeft BRO (Uhrzeit)

// Farben: Augen und Akzente (Schrift, Balken, Punkte) getrennt einstellbar
const int COLOR_COUNT = 3;
const uint16_t COLORS[COLOR_COUNT] = {0x07FF, 0xFAE0, 0xFFFF};   // Tuerkis, Bro-Kartell-Orange #F95F00, Weiss
const char* COLOR_NAMES[COLOR_COUNT] = {"Türkis", "Orange", "Weiß"};
int eyeIdx = 0, accIdx = 0;          // gespeichert als "ceye" / "cacc"
uint16_t eyeColor = 0x07FF;
uint16_t accColor = 0x07FF;
#define BRO_CYAN accColor            // alle Akzente
#define BRO_EYES eyeColor            // Augen, Mund, Z

// Drehung: 0 = USB-Kabel unten. Falls das Bild auf dem Kopf steht: 2 eintragen
const int ROTATION = 0;


// =================================
// DISPLAY (Einstellungen fuer das Freenove-Board)
// =================================

// (stehen in der Datei display_freenove.h im selben Ordner)
#include "display_freenove.h"   // Display + Touch
#include "bro_fonts.h"          // glatte Schriften

LGFX tft;
LGFX_Sprite canvas(&tft);   // Bild wird erst hier gemalt, dann in einem Rutsch angezeigt
LGFX_Sprite prevFrame(&tft);  // letztes Bild, fuer die Wisch-Animation

// Glatte Schriften (Datei bro_fonts.h im selben Ordner, Schrift "Inter")
struct BroFont {
  lgfx::PointerWrapper data;
  lgfx::VLWfont font;
  void begin(const uint8_t* src) { data.set(src); font.loadFont(&data); }
};
BroFont fontS, fontM, fontL, fontXL, fontXXL;
#define FONT_S   (&fontS.font)     // 16 px: kleine Texte
#define FONT_M   (&fontM.font)     // 21 px: Ueberschriften, Knoepfe
#define FONT_L   (&fontL.font)     // 30 px: Wochentag
#define FONT_XL  (&fontXL.font)    // 54 px: Temperatur (nur Ziffern)
#define FONT_XXL (&fontXXL.font)   // 78 px: grosse Uhr (nur Ziffern)

// Wisch-Animation
uint32_t animStart = 0;
int animDir = 0;                  // 0 = keine Animation, 1 / -1 = Richtung
const uint32_t ANIM_MS = 260;
const int W = 240, H = 320;


// =================================
// ZUSTAND
// =================================

enum Screen { SCR_FACE, SCR_CLOCK, SCR_WEATHER, SCR_CAL, SCR_SETTINGS, SCR_PC, SCR_MENU, SCR_COUNT };
Screen screen = SCR_FACE;
enum WeatherIcon { W_SUN, W_PARTLY, W_CLOUD, W_FOG, W_RAIN, W_SNOW, W_THUNDER };

// Augen
uint32_t nextBlink = 0, blinkStart = 0;
bool blinking = false;
float lookX = 0, lookTarget = 0;
float lookY = 0, lookTargetY = 0;
uint32_t nextLook = 0;
uint32_t happyUntil = 0, nextHappy = 0;

// Knopf
bool btnDown = false, btnLongDone = false;
uint32_t btnDownAt = 0;
uint32_t wakeUntil = 0;     // nachts nach Knopfdruck kurz wach

// Touch
bool touchDown = false;
int touchStartX = 0, touchStartY = 0, touchLastX = 0, touchLastY = 0;
uint32_t touchStartAt = 0;
const int SWIPE_MIN = 45;           // so weit (Pixel) muss man mindestens wischen

// Wetter
float weatherLat = 0, weatherLon = 0;
bool weatherLocOk = false, weatherOk = false;
float weatherTemp = 0, todayMax = 0, todayMin = 0, tomorrowMax = 0, tomorrowMin = 0;
int weatherCode = -1, todayCode = -1, tomorrowCode = -1;
char weatherError[24] = "Wetter kommt...";
uint32_t nextWeather = 0;

// 1.1: Akku
float batVolt = 0;          // geglaettete Spannung, 0 = noch nicht gemessen
float batTrendRef = 0;      // Spannung vor ein paar Minuten (fuer "laedt")
uint32_t batNext = 0, batTrendAt = 0;
bool batCharging = false;
bool batHint = false;       // 1.2: Spannung sagt "laedt" (Sprung oder steigt)
float batSpread = 0;        // 1.5: Schwankung der Messung (V), ohne Akku gross
float batSpreadMax = 0;     // 1.5: groesste Schwankung der letzten Messungen

uint32_t nextFrame = 0;

// Netz + gespeicherte Einstellungen
WebServer server(80);
DNSServer dns;
Preferences prefs;
String wifiSsid, wifiPass, city;
bool setupMode = false, mdnsStarted = false;
String scanOptions;

// Laptop (Kopplung)
String pairedToken, pairedName;      // nur ein Laptop gleichzeitig
String pcMode = "";                  // active, look, idle, sleep, angry oder shutdown
int workMin = -1;                    // Arbeitszeit vom Laptop in Minuten (-1 = unbekannt)
int workLimit = 120;                 // ab hier Pause-Erinnerung
uint32_t nextNag = 0;                // naechste Pause-Erinnerung (Sprechblase)
uint32_t pcLastSeen = 0;
const uint32_t LAPTOP_TIMEOUT = 90000;   // 90 s nichts gehoert = offline
bool pairPending = false;
String pairName, pairNonce;
uint32_t pairUntil = 0;
String pairResultNonce, pairResultToken;
int pairResultState = 0;             // 1 = ja, 2 = nein

// Sprechblase (Text vom Laptop)
String sayText;
uint32_t sayUntil = 0;

// 2.0: PC-Info (schickt BRO AI Connect ab 0.5 ueber /api/pc)
int pcCpu = -1, pcRam = -1, pcDisk = -1, pcBat = -1, pcUpMin = -1;
bool pcAc = false;
float pcDown = 0, pcUp = 0;          // Netz in kB/s
uint32_t pcInfoAt = 0;               // wann zuletzt Werte kamen (0 = nie)
uint32_t menuAt = 0;                 // 2.0: wann das Menue geoeffnet / zuletzt benutzt wurde

// Update uebers WLAN
bool updAskPending = false;
String updNonce, updResultNonce, updKey;
int updResultState = 0;            // 1 = erlaubt, 2 = abgelehnt
uint32_t updAskUntil = 0, updKeyUntil = 0, restartAt = 0;
bool updAllowed = false, updOk = false;
String updError;
size_t updTotal = 0, updDone = 0;
int updLastPct = -1;

// spaeter im Code
void rr(int x, int y, int w, int h, int r, uint16_t c);
void smoothArc(int cx, int cy, float r, float half, float a0, float a1, uint16_t c);
void drawOverlays();
void drawLaptopIcon(int x, int y, uint16_t c);
bool laptopOnline();
bool pairTap(int x, int y);
void finishUpdAsk(bool yes);
void drawAskBox(const char* title, const char* name, const char* l1, const char* l2);
void settingsTap(int x, int y);
void drawSettings();
void resetWifi();
void drawWeatherIcon(int code, int cx, int cy, float s);
void drawTemp(float v, int x, int y, uint16_t col);

// Bild wandert alle 2 Minuten ein paar Pixel, damit sich nichts einbrennt
int shiftX = 0, shiftY = 0;
uint32_t nextShift = 0;
int curBright = -1;
int previewBright = 0;
uint32_t previewUntil = 0;

const char* WEEKDAYS[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
const char* MONTHS[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli",
                        "August", "September", "Oktober", "November", "Dezember"};


// =================================
// HILFEN
// =================================

bool timeOk(tm& t) {
  return getLocalTime(&t, 0) && t.tm_year >= (2024 - 1900);
}

// schlaeft BRO gerade? Nachts ja - ausser der Laptop wird benutzt.
// Laptop aus/Standby: immer. Antippen weckt ihn kurz (wakeUntil).
bool laptopActive();
bool broSleeping() {
  if (millis() <= wakeUntil) return false;
  if (pcMode == "shutdown" || pcMode == "sleep") return true;
  return isNight() && !laptopActive();
}

bool isNight() {
  struct tm t;
  if (!timeOk(t)) return false;
  return t.tm_hour >= NIGHT_FROM || t.tm_hour < NIGHT_TO;
}

void textCenter(const char* s, int y) {
  canvas.setTextDatum(textdatum_t::top_center);
  canvas.drawString(s, W / 2, y);
  canvas.setTextDatum(textdatum_t::top_left);
}

// Grad-Zeichen (die Schriften haben keins) -> kleiner Kreis
void drawDegree(int x, int y, int r, uint16_t col) {
  canvas.drawCircle(x, y, r, col);
  canvas.drawCircle(x, y, r - 1, col);
}

// Wochenende im Kalender: orange, bei orangen Akzenten goldgelb
uint16_t weekendColor() { return accIdx == 1 ? 0xFE60 : TFT_ORANGE; }

void setColors() {
  if (eyeIdx < 0 || eyeIdx >= COLOR_COUNT) eyeIdx = 0;
  if (accIdx < 0 || accIdx >= COLOR_COUNT) accIdx = 0;
  eyeColor = COLORS[eyeIdx];
  accColor = COLORS[accIdx];
}

// kleine Punkte unten: auf welcher Seite bin ich?
void drawPageDots() {
  return;   // 2.0: keine Seiten-Punkte mehr (Apps statt Wischen)
  for (int i = 0; i < SCR_COUNT; i++) {
    int x = W / 2 - (SCR_COUNT - 1) * 7 + i * 14;
    if (i == screen) canvas.fillSmoothCircle(x, 313, 3, BRO_CYAN);
    else canvas.drawCircle(x, 313, 3, 0x4208);
  }
}

void show() {
  drawOverlays();
  drawPageDots();
  if (animDir != 0) {
    // Wisch-Animation: altes Bild gleitet raus, neues rein (bremst am Ende ab)
    float t = (millis() - animStart) / (float)ANIM_MS;
    if (t >= 1.0f) {
      animDir = 0;
    } else {
      float e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
      int off = (int)(W * e);
      prevFrame.pushSprite(-animDir * off + shiftX, shiftY);
      canvas.pushSprite(animDir * (W - off) + shiftX, shiftY);
      return;
    }
  }
  canvas.pushSprite(shiftX, shiftY);
}

// abgerundetes Rechteck mit glatten Kanten
void rr(int x, int y, int w, int h, int r, uint16_t c) {
  if (w <= 0 || h <= 0) return;
  if (r > w / 2) r = w / 2;
  if (r > h / 2) r = h / 2;
  canvas.fillSmoothRoundRect(x, y, w, h, r, c);
}

// Bogen mit glatten Kanten und runden Enden (Winkel wie bei fillArc: 0 = rechts, im Uhrzeigersinn)
void smoothArc(int cx, int cy, float r, float half, float a0, float a1, uint16_t c) {
  const float step = 6;
  float px = cx + cosf(a0 * DEG_TO_RAD) * r, py = cy + sinf(a0 * DEG_TO_RAD) * r;
  for (float a = a0 + step; a < a1 + step; a += step) {
    float aa = a > a1 ? a1 : a;
    float nx = cx + cosf(aa * DEG_TO_RAD) * r, ny = cy + sinf(aa * DEG_TO_RAD) * r;
    canvas.drawWideLine(px, py, nx, ny, half, c);
    px = nx;
    py = ny;
  }
}

void updateShift() {
  if (millis() < nextShift) return;
  nextShift = millis() + 120000;
  shiftX = random(-2, 3);
  shiftY = random(-2, 3);
  tft.fillScreen(TFT_BLACK);   // Rand vom alten Platz loeschen
}

// ---------- 1.1: Akku ----------
// 1.5: Ohne Akku liefert die Ladeschaltung am USB trotzdem ca. 4,2 V, die aber
// staendig springt (laden - voll - laden ...). Ein echter Akku haelt die Spannung ruhig.
// 1.6 gemessen: mit Akku 3,92 V +-0,01 / ohne Akku 4,16 V +-0,05
bool batMissing = false;
bool batPresent() { return batVolt > 2.8f && !batMissing; }

int batPercent() {
  // Ruhespannung einer LiPo-Zelle -> Prozent (ungefaehr)
  static const float V[] = {3.30, 3.55, 3.68, 3.74, 3.80, 3.87, 3.95, 4.03, 4.10, 4.18};
  static const int   P[] = {0,    5,    15,   25,   40,   55,   70,   82,   92,   100};
  if (batVolt <= V[0]) return 0;
  for (int i = 1; i < 10; i++) {
    if (batVolt <= V[i]) return P[i - 1] + (int)((batVolt - V[i - 1]) / (V[i] - V[i - 1]) * (P[i] - P[i - 1]));
  }
  return 100;
}

void updateBattery() {
  uint32_t now = millis();
  if (now < batNext) return;
  batNext = now + 5000;
  uint32_t mv = 0, mn = 99999, mx = 0;
  for (int i = 0; i < 64; i++) {   // ca. 20 ms lang messen
    uint32_t m = analogReadMilliVolts(BAT_PIN);
    mv += m;
    if (m < mn) mn = m;
    if (m > mx) mx = m;
    delayMicroseconds(250);
  }
  float v = mv / 64.0f * 2.0f / 1000.0f;
  batSpread = (mx - mn) * 2.0f / 1000.0f;
  // groesste Schwankung merken, langsam vergessen (damit das Symbol nicht flackert)
  batSpreadMax = batSpread > batSpreadMax ? batSpread : batSpreadMax * 0.7f + batSpread * 0.3f;
  // 1.6: ohne Akku: hohe Spannung (ca. 4,2 V) UND unruhig. Mit Abstand (Hysterese),
  // damit das Symbol nicht hin und her springt.
  if (!batMissing && batSpreadMax >= 0.035f && v > 4.05f) batMissing = true;
  if (batMissing && (batSpreadMax < 0.02f || v < 4.0f)) batMissing = false;
  // 1.2: Kabel rein = Spannung springt sofort hoch, Kabel raus = faellt
  if (batVolt > 0 && v - batVolt > 0.03f) batHint = true;
  if (batVolt > 0 && batVolt - v > 0.03f) batHint = false;
  batVolt = batVolt == 0 ? v : batVolt * 0.8f + v * 0.2f;
  // 1.3: ohne Strom wird der Akku immer leerer, die Spannung faellt also stetig.
  // Faellt sie 15 Minuten lang nicht, haengt BRO am Strom (laedt oder ist voll).
  if (batTrendAt == 0) { batTrendAt = now; batTrendRef = batVolt; }
  if (now - batTrendAt > 900000UL) {
    float d = batVolt - batTrendRef;
    if (d > -0.002f) batHint = true;
    if (d < -0.006f) batHint = false;
    batTrendRef = batVolt;
    batTrendAt = now;
  }
  // am Laptop eingesteckt (USB meldet sich) = laedt sicher
  batCharging = HWCDC::isPlugged() || batHint;
}

void drawBatteryIcon(int x, int y) {
  int pct = batPercent();
  uint16_t c = pct <= 15 ? TFT_RED : pct <= 35 ? TFT_YELLOW : TFT_GREEN;
  canvas.drawRoundRect(x, y, 20, 11, 2, TFT_LIGHTGREY);
  canvas.fillRect(x + 20, y + 3, 2, 5, TFT_LIGHTGREY);
  int w = (16 * pct + 50) / 100;
  if (w > 0) canvas.fillRect(x + 2, y + 2, w, 7, c);
  if (batCharging) {   // kleiner Blitz
    canvas.fillTriangle(x + 11, y - 1, x + 6, y + 6, x + 10, y + 6, TFT_WHITE);
    canvas.fillTriangle(x + 9, y + 5, x + 13, y + 5, x + 8, y + 12, TFT_WHITE);
  }
}

void drawHeader(const char* title) {
  // 1.4: Ueberschrift links; ohne Titel (Gesicht) steht dort "BRO AI 2"
  String s = (title && title[0]) ? String(title) : String("BRO AI 2");
  canvas.setFont(FONT_S);   // kann Umlaute
  canvas.setTextColor(BRO_CYAN);
  const int maxW = W - 100;   // rechts sind Akku, Laptop und WLAN
  if (canvas.textWidth(s) > maxW) {   // zu lang (z. B. langer Ortsname): kuerzen
    while (s.length() > 1 && canvas.textWidth(s + "..") > maxW) s.remove(s.length() - 1);
    s += "..";
  }
  canvas.drawString(s, 8, 5);

  // Laptop-Symbol: gruen = verbunden, grau = gekoppelt, aber nicht da
  if (pairedToken.length()) drawLaptopIcon(W - 56, 6, laptopOnline() ? TFT_GREEN : 0x6B4D);

  // 1.1: Akku links neben dem Laptop (seit 1.4 auf jedem Bildschirm)
  if (batPresent()) drawBatteryIcon(W - 84, 7);

  // WLAN-Anzeige rechts
  bool on = WiFi.status() == WL_CONNECTED;
  uint16_t c = on ? TFT_GREEN : TFT_RED;
  for (int i = 0; i < 3; i++) {
    canvas.fillRect(W - 30 + i * 7, 16 - i * 4, 5, 4 + i * 4, on || i == 0 ? c : 0x4208);
  }
  canvas.drawFastHLine(0, 24, W, 0x2945);
}


// =================================
// GESICHT
// =================================

void drawFace() {

  uint32_t now = millis();
  canvas.fillSprite(TFT_BLACK);
  drawHeader("");

  // schlaeft nachts, oder wenn der Laptop heruntergefahren wurde
  bool sleeping = broSleeping();
  int breathe = (int)lroundf(sinf(now / 900.0f) * 3);
  int cy = 140 + breathe;

  if (sleeping) {

    // geschlossene Augen + schwebende Z
    for (int e = 0; e < 2; e++) {
      int cx = e == 0 ? 70 : 170;
      smoothArc(cx, cy - 20, 35, 3.5f, 25, 155, BRO_EYES);
    }
    canvas.setFont(FONT_L);
    canvas.setTextColor(BRO_EYES);
    float t = now / 700.0f;
    canvas.drawString("Z", 160, 62 + (int)(sinf(t) * 3));
    canvas.setFont(FONT_M);
    canvas.drawString("Z", 190, 46 + (int)(sinf(t + 1) * 3));
    canvas.setFont(FONT_S);
    canvas.drawString("Z", 212, 36 + (int)(sinf(t + 2) * 3));

  } else {

    // Blinzeln
    if (!blinking && now >= nextBlink) {
      blinking = true;
      blinkStart = now;
    }
    float open = 1.0f;
    if (blinking) {
      uint32_t b = now - blinkStart;
      if (b < 90) open = 1.0f - b / 90.0f;
      else if (b < 180) open = (b - 90) / 90.0f;
      else {
        blinking = false;
        nextBlink = now + random(2000, 6000);
        if (random(0, 6) == 0) nextBlink = now + 250;   // manchmal doppelt
      }
    }
    if (pcMode == "idle" && open > 0.45f) open = 0.45f;   // Laptop macht Pause: BRO wird muede

    // Umschauen (sucht dich: schneller und weiter hin und her)
    bool searching = pcMode == "look" && laptopOnline();
    bool angry = pcMode == "angry" && laptopOnline();
    if (now >= nextLook) {
      int r = random(0, 10);
      if (searching) {
        lookTarget = lookTarget > 0 ? -14 : 14;
        lookTargetY = random(-10, 11);
        nextLook = now + random(700, 1400);
      } else {
        lookTarget = r < 4 ? 0 : (r < 6 ? -14 : (r < 8 ? 14 : random(-14, 15)));
        lookTargetY = random(0, 3) == 0 ? random(-16, 17) : 0;
        nextLook = now + random(1500, 4500);
      }
    }
    if (angry && now >= nextNag) {
      nextNag = now + 300000;
      sayText = "Pause! Kurz aufstehen";
      sayUntil = now + 7000;
    }
    lookX += (lookTarget - lookX) * 0.15f;
    lookY += (lookTargetY - lookY) * 0.15f;

    // ab und zu freut er sich (^ ^)
    if (now >= nextHappy && !angry) {
      happyUntil = now + 2500;
      nextHappy = now + random(40000, 90000);
    }
    bool happy = now < happyUntil;

    for (int e = 0; e < 2; e++) {
      int cx = (e == 0 ? 70 : 170) + (int)(lookX * 0.4f);
      if (happy) {
        smoothArc(cx, cy + 10, 34, 4.5f, 200, 340, BRO_EYES);   // ^ ^
      } else {
        int h = (int)(110 * open);
        if (h < 8) h = 8;
        rr(cx - 36, cy - h / 2, 72, h, h < 46 ? h / 2 : 24, BRO_EYES);

        // Pupille mit Glanzpunkt (wie beim kleinen BRO), bleibt im Auge
        if (h > 24) {
          int px = cx + (int)(lookX * 1.1f);
          int py = cy + 6 + (int)lookY;
          canvas.setClipRect(cx - 36, cy - h / 2, 72, h);
          canvas.fillSmoothCircle(px, py, 17, TFT_BLACK);
          canvas.fillSmoothCircle(px + 6, py - 7, 5, TFT_WHITE);
          canvas.clearClipRect();
        }
        // boese: schraege Augenlider zur Mitte hin
        if (angry) {
          int top = cy - h / 2 - 2;
          if (e == 0) canvas.fillTriangle(cx - 40, top, cx + 40, top, cx + 40, top + 30, TFT_BLACK);
          else canvas.fillTriangle(cx - 40, top, cx + 40, top, cx - 40, top + 30, TFT_BLACK);
        }
      }
    }

    // Mund (boese: nach unten)
    int mx = 120 + (int)(lookX / 2);
    if (angry && !happy) smoothArc(mx, 238 + breathe, 22, 3.0f, 215, 325, BRO_EYES);
    else smoothArc(mx, 214 + breathe, 22, 3.0f, 35, 145, BRO_EYES);

    // sucht dich: Fragezeichen
    if (searching) {
      canvas.setFont(FONT_L);
      canvas.setTextColor(BRO_EYES);
      canvas.drawString("?", 204, 50 + (int)(sinf(now / 300.0f) * 4));
    }
  }

  // unten klein die Uhrzeit
  struct tm t;
  if (timeOk(t)) {
    char buf[8];
    strftime(buf, sizeof(buf), "%H:%M", &t);
    canvas.setFont(FONT_M);
    canvas.setTextColor(sleeping ? 0x4208 : TFT_DARKGREY);
    textCenter(buf, 282);
  } else if (WiFi.status() != WL_CONNECTED) {
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_DARKGREY);
    textCenter("WLAN?", 282);
  }

  show();
}


// =================================
// UHR
// =================================

void drawClock() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader("< Uhr");

  struct tm t;
  if (!timeOk(t)) {
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_LIGHTGREY);
    textCenter(WiFi.status() == WL_CONNECTED ? "Uhrzeit kommt..." : "Kein WLAN", 140);
    show();
    return;
  }

  char buf[24];
  strftime(buf, sizeof(buf), "%H:%M", &t);
  canvas.setFont(FONT_XXL);
  canvas.setTextColor(TFT_WHITE);
  textCenter(buf, 50);

  // Sekunden als Balken
  int sec = t.tm_sec;
  canvas.drawRoundRect(20, 146, 200, 8, 4, 0x4208);
  rr(20, 146, 4 + sec * 196 / 59, 8, 4, BRO_CYAN);

  canvas.setFont(FONT_L);
  canvas.setTextColor(BRO_CYAN);
  textCenter(WEEKDAYS[t.tm_wday], 170);

  snprintf(buf, sizeof(buf), "%d. %s %d", t.tm_mday, MONTHS[t.tm_mon], t.tm_year + 1900);
  canvas.setFont(FONT_M);
  canvas.setTextColor(TFT_LIGHTGREY);
  textCenter(buf, 212);

  // Smart Work Timer: Arbeitszeit vom Laptop
  if (workMin >= 0 && laptopOnline() && pcMode != "sleep" && pcMode != "shutdown") {
    bool over = workMin >= workLimit;
    snprintf(buf, sizeof(buf), "Arbeitszeit %d:%02d h", workMin / 60, workMin % 60);
    canvas.setFont(FONT_S);
    canvas.setTextColor(over ? TFT_RED : 0x8C71);
    textCenter(buf, 240);
    int pct = workMin >= workLimit ? 100 : workMin * 100 / workLimit;
    canvas.drawRoundRect(60, 260, 120, 6, 3, 0x4208);
    rr(60, 260, 6 + pct * 114 / 100, 6, 3, over ? TFT_RED : BRO_CYAN);
  }

  // kleines Wetter unten
  if (weatherOk) {
    drawWeatherIcon(weatherCode, 92, 292, 0.8f);
    canvas.setFont(FONT_M);
    drawTemp(weatherTemp, 122, 280, TFT_WHITE);
  }

  show();
}


// =================================
// WETTER
// =================================

WeatherIcon iconForCode(int code) {
  if (code == 0) return W_SUN;
  if (code == 1 || code == 2) return W_PARTLY;
  if (code == 3) return W_CLOUD;
  if (code == 45 || code == 48) return W_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return W_SNOW;
  if (code >= 95) return W_THUNDER;
  return W_RAIN;
}

const char* textForCode(int code) {
  if (code == 0) return "Sonnig";
  if (code == 1) return "Heiter";
  if (code == 2) return "Wolkig";
  if (code == 3) return "Bedeckt";
  if (code == 45 || code == 48) return "Nebel";
  if (code >= 51 && code <= 57) return "Niesel";
  if (code >= 61 && code <= 67) return "Regen";
  if (code >= 71 && code <= 77) return "Schnee";
  if (code >= 80 && code <= 82) return "Schauer";
  if (code == 85 || code == 86) return "Schnee";
  if (code >= 95) return "Gewitter";
  return "?";
}

void drawCloud(int cx, int cy, float s, uint16_t color) {
  canvas.fillSmoothCircle(cx - 9 * s, cy + 3 * s, 8 * s, color);
  canvas.fillSmoothCircle(cx + 1 * s, cy - 3 * s, 11 * s, color);
  canvas.fillSmoothCircle(cx + 11 * s, cy + 3 * s, 8 * s, color);
  canvas.fillRect(cx - 9 * s, cy + 3 * s, 20 * s, 8 * s, color);
}

void drawSun(int cx, int cy, float s) {
  canvas.fillSmoothCircle(cx, cy, 9 * s, TFT_YELLOW);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    canvas.drawWideLine(cx + cosf(a) * 12 * s, cy + sinf(a) * 12 * s,
                        cx + cosf(a) * 17 * s, cy + sinf(a) * 17 * s, s, TFT_YELLOW);
  }
}

void drawWeatherIcon(int code, int cx, int cy, float s) {

  switch (iconForCode(code)) {
    case W_SUN:
      drawSun(cx, cy, s);
      break;
    case W_PARTLY:
      drawSun(cx - 7 * s, cy - 6 * s, s * 0.8f);
      drawCloud(cx + 3 * s, cy + 4 * s, s * 0.9f, TFT_LIGHTGREY);
      break;
    case W_CLOUD:
      drawCloud(cx, cy, s, TFT_LIGHTGREY);
      break;
    case W_FOG:
      for (int i = 0; i < 4; i++) {
        rr(cx - 16 * s, cy - 10 * s + i * 7 * s, 32 * s, 3 * s + 1, 2, TFT_LIGHTGREY);
      }
      break;
    case W_RAIN:
      drawCloud(cx, cy - 5 * s, s, TFT_LIGHTGREY);
      for (int i = -1; i <= 1; i++) {
        canvas.drawWideLine(cx + i * 8 * s, cy + 9 * s, cx + i * 8 * s - 3 * s, cy + 17 * s, s * 0.8f, TFT_BLUE);
      }
      break;
    case W_SNOW:
      drawCloud(cx, cy - 5 * s, s, TFT_LIGHTGREY);
      for (int i = -1; i <= 1; i++) {
        canvas.fillSmoothCircle(cx + i * 8 * s, cy + 12 * s + (i == 0 ? 4 * s : 0), 2 * s + 1, TFT_WHITE);
      }
      break;
    case W_THUNDER:
      drawCloud(cx, cy - 5 * s, s, TFT_DARKGREY);
      canvas.fillTriangle(cx + 2 * s, cy + 6 * s, cx - 6 * s, cy + 14 * s, cx, cy + 14 * s, TFT_YELLOW);
      canvas.fillTriangle(cx, cy + 12 * s, cx + 6 * s, cy + 12 * s, cx - 3 * s, cy + 22 * s, TFT_YELLOW);
      break;
  }
}

// Temperatur mit Grad-Zeichen
void drawTemp(float v, int x, int y, uint16_t col) {
  char buf[8];
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(v));
  canvas.setTextColor(col);
  canvas.drawString(buf, x, y);
  int w = canvas.textWidth(buf);
  int r = canvas.fontHeight() / 9 + 2;
  drawDegree(x + w + r + 2, y + r + 2, r, col);
}

void drawWeather() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader(city.length() ? (String("< ") + city).c_str() : "< Wetter");

  if (!weatherOk) {
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_LIGHTGREY);
    textCenter(city.length() == 0 ? "Stadt fehlt" : (WiFi.status() == WL_CONNECTED ? weatherError : "Kein WLAN"), 140);
    show();
    return;
  }

  // jetzt gross
  drawWeatherIcon(weatherCode, 120, 82, 2.4f);
  canvas.setFont(FONT_XL);
  char buf[24];
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(weatherTemp));
  drawTemp(weatherTemp, 120 - canvas.textWidth(buf) / 2 - 6, 134, TFT_WHITE);
  canvas.setFont(FONT_M);
  canvas.setTextColor(BRO_CYAN);
  textCenter(textForCode(weatherCode), 192);

  canvas.drawFastHLine(10, 226, 220, 0x2945);
  canvas.drawFastVLine(120, 234, 68, 0x2945);

  // heute / morgen
  for (int i = 0; i < 2; i++) {
    int cx = i == 0 ? 60 : 180;
    canvas.setFont(FONT_S);
    canvas.setTextColor(BRO_CYAN);
    canvas.setTextDatum(textdatum_t::top_center);
    canvas.drawString(i == 0 ? "Heute" : "Morgen", cx, 236);
    drawWeatherIcon(i == 0 ? todayCode : tomorrowCode, cx, 268, 0.75f);
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_WHITE);
    snprintf(buf, sizeof(buf), "%d / %d",
             (int)lroundf(i == 0 ? todayMin : tomorrowMin), (int)lroundf(i == 0 ? todayMax : tomorrowMax));
    canvas.drawString(buf, cx, 286);
    canvas.setTextDatum(textdatum_t::top_left);
  }

  show();
}

// --- Wetterdaten holen (Open-Meteo, ohne Anmeldung) ---

String httpGet(const String& url) {
  HTTPClient http;
  http.setTimeout(4000);
  if (!http.begin(url)) return "";
  int code = http.GET();
  String body = (code == 200) ? http.getString() : "";
  http.end();
  return body;
}

bool readNumber(const String& s, const char* key, int from, float& out) {
  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0) return false;
  out = s.substring(i + k.length()).toFloat();
  return true;
}

bool readArray2(const String& s, const char* key, int from, float& a, float& b) {
  String k = String("\"") + key + "\":[";
  int i = s.indexOf(k, from);
  if (i < 0) return false;
  int start = i + k.length();
  int comma = s.indexOf(',', start);
  if (comma < 0) return false;
  a = s.substring(start, comma).toFloat();
  b = s.substring(comma + 1).toFloat();
  return true;
}

String urlEncode(const char* text) {
  String out;
  for (const char* p = text; *p; p++) {
    char c = *p;
    if (isalnum((unsigned char)c) || c == '-' || c == '.' || c == '_') {
      out += c;
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      out += buf;
    }
  }
  return out;
}

void updateWeather() {

  if (WiFi.status() != WL_CONNECTED || city.length() == 0) return;

  if (!weatherLocOk) {
    String geo = httpGet(String("http://geocoding-api.open-meteo.com/v1/search?count=1&language=de&format=json&name=")
                         + urlEncode(city.c_str()));
    int r = geo.indexOf("\"results\"");
    if (r >= 0 && readNumber(geo, "latitude", r, weatherLat) && readNumber(geo, "longitude", r, weatherLon)) {
      weatherLocOk = true;
    } else {
      strcpy(weatherError, geo.length() ? "Stadt unbekannt" : "Kein Wetter");
      return;
    }
  }

  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + String(weatherLat, 3) +
               "&longitude=" + String(weatherLon, 3) +
               "&current=temperature_2m,weather_code" +
               "&daily=weather_code,temperature_2m_max,temperature_2m_min" +
               "&timezone=Europe%2FBerlin&forecast_days=2";
  String w = httpGet(url);

  int cur = w.indexOf("\"current\":{");
  int day = w.indexOf("\"daily\":{");
  float code = -1, tCode = -1, dCode = -1;
  if (cur >= 0 && day >= 0 &&
      readNumber(w, "temperature_2m", cur, weatherTemp) &&
      readNumber(w, "weather_code", cur, code) &&
      readArray2(w, "weather_code", day, dCode, tCode) &&
      readArray2(w, "temperature_2m_max", day, todayMax, tomorrowMax) &&
      readArray2(w, "temperature_2m_min", day, todayMin, tomorrowMin)) {
    weatherCode = (int)code;
    todayCode = (int)dCode;
    tomorrowCode = (int)tCode;
    weatherOk = true;
  } else if (!weatherOk) {
    strcpy(weatherError, "Kein Wetter");
  }
}


// =================================
// KALENDER
// =================================

void drawCalendar() {

  canvas.fillSprite(TFT_BLACK);

  struct tm t;
  if (!timeOk(t)) {
    drawHeader("< Kalender");
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_LIGHTGREY);
    textCenter("Datum kommt...", 140);
    show();
    return;
  }

  char title[24];
  snprintf(title, sizeof(title), "%s %d", MONTHS[t.tm_mon], t.tm_year + 1900);
  drawHeader("< Kalender");
  canvas.setFont(FONT_M);
  canvas.setTextColor(TFT_WHITE);
  textCenter(title, 36);

  // Wochentag des 1. und Anzahl Tage
  struct tm first = t;
  first.tm_mday = 1;
  first.tm_hour = 12;
  mktime(&first);
  int startCol = (first.tm_wday + 6) % 7;   // Montag = 0
  struct tm last = t;
  last.tm_mon += 1;
  last.tm_mday = 0;                          // Tag 0 des naechsten Monats = letzter Tag
  last.tm_hour = 12;
  mktime(&last);
  int days = last.tm_mday;

  const char* heads[] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  const int x0 = 4, colW = 33, y0 = 70, rowH = 36;

  canvas.setFont(FONT_S);
  canvas.setTextDatum(textdatum_t::top_center);
  for (int c = 0; c < 7; c++) {
    canvas.setTextColor(c >= 5 ? weekendColor() : BRO_CYAN);
    canvas.drawString(heads[c], x0 + c * colW + colW / 2, y0);
  }

  canvas.setTextDatum(textdatum_t::middle_center);
  for (int d = 1; d <= days; d++) {
    int pos = startCol + d - 1;
    int c = pos % 7, r = pos / 7;
    int cx = x0 + c * colW + colW / 2;
    int cy = y0 + 36 + r * rowH;
    if (d == t.tm_mday) {
      rr(cx - 15, cy - 13, 30, 26, 8, BRO_CYAN);
      canvas.setTextColor(TFT_BLACK);
    } else {
      canvas.setTextColor(c >= 5 ? weekendColor() : TFT_WHITE);
    }
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", d);
    canvas.drawString(buf, cx, cy);
  }
  canvas.setTextDatum(textdatum_t::top_left);

  show();
}


// =================================
// NETZ: WLAN-EINRICHTUNG, NAME IM NETZ, SCHNITTSTELLE FUER DEN LAPTOP
// =================================

String jsonEscape(const String& s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

String htmlEscape(const String& s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else o += c;
  }
  return o;
}

void sendJson(int code, const String& body) {
  server.send(code, "application/json; charset=utf-8", body);
}

bool laptopActive() {
  return (pcMode == "active" || pcMode == "look" || pcMode == "angry") && laptopOnline();
}

bool laptopOnline() {
  return pairedToken.length() > 0 && pcLastSeen > 0 && millis() - pcLastSeen < LAPTOP_TIMEOUT;
}

// ---------- WLAN-Einrichtung (eigenes WLAN "BRO-AI-2-Setup") ----------

const char PAGE_STYLE[] PROGMEM = R"rawliteral(<meta name=viewport content="width=device-width,initial-scale=1">
<style>body{font-family:sans-serif;background:#05070b;color:#e8eef5;max-width:420px;margin:auto;padding:16px}
h1{color:#00e5ff;font-size:24px}label{display:block;margin-top:14px;color:#8aa}input,select,button{width:100%;font-size:17px;padding:10px;margin-top:4px;border-radius:10px;border:1px solid #234;background:#0c1118;color:#fff;box-sizing:border-box}
button{background:#00b8d4;color:#000;font-weight:bold;border:0;margin-top:18px}button.grau{background:#2a3440;color:#fff}.k{color:#8aa;font-size:14px}</style>)rawliteral";

void handleSetupRoot() {
  String p = F("<!DOCTYPE html><html><head><meta charset=utf-8><title>BRO AI 2 einrichten</title>");
  p += FPSTR(PAGE_STYLE);
  p += F("</head><body><h1>BRO AI 2 einrichten</h1><form method=post action=/save>"
         "<label>WLAN</label><select name=ssid>");
  p += scanOptions;
  p += F("</select><label>oder WLAN-Name selbst eintippen</label><input name=ssid2 placeholder='nur wenn es oben fehlt'>"
         "<label>WLAN-Passwort</label><input name=pass type=password>"
         "<label>Stadt f&uuml;r das Wetter</label><input name=city value='");
  p += htmlEscape(city);
  p += F("' placeholder='z. B. Berlin'><button>Speichern</button></form>"
         "<p class=k>Das Passwort bleibt nur auf BRO gespeichert.</p></body></html>");
  server.send(200, "text/html; charset=utf-8", p);
}

void handleSetupSave() {
  String s = server.arg("ssid2");
  s.trim();
  if (s.length() == 0) s = server.arg("ssid");
  String c = server.arg("city");
  c.trim();
  if (s.length() == 0) {
    server.send(400, "text/html; charset=utf-8", "Bitte ein WLAN ausw&auml;hlen. <a href=/>Zur&uuml;ck</a>");
    return;
  }
  prefs.putString("ssid", s);
  prefs.putString("pass", server.arg("pass"));
  prefs.putString("city", c);
  String p = F("<!DOCTYPE html><html><head><meta charset=utf-8>");
  p += FPSTR(PAGE_STYLE);
  p += F("</head><body><h1>Gespeichert!</h1><p>BRO startet neu und verbindet sich mit dem WLAN.</p>"
         "<p class=k>Danach ist er im Heimnetz unter <b>http://bro-ai-2.local</b> erreichbar.</p></body></html>");
  server.send(200, "text/html; charset=utf-8", p);
  delay(1500);
  ESP.restart();
}

void scanWifi() {
  int n = WiFi.scanNetworks();
  scanOptions = "";
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    bool dup = false;
    for (int j = 0; j < i; j++) if (WiFi.SSID(j) == s) dup = true;
    if (dup) continue;
    scanOptions += "<option";
    if (s == wifiSsid) scanOptions += " selected";
    scanOptions += ">" + htmlEscape(s) + "</option>";
  }
}

void redirectToSetup() {
  server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/html", "<a href=http://192.168.4.1/>Einrichtung</a>");
}

void startSetupMode() {
  Serial.println("[BRO] Einrichtung startet");
  setupMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  delay(100);
  scanWifi();
  Serial.println("[BRO] WLAN-Suche fertig");
  WiFi.softAP(SETUP_AP);
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());          // jede Adresse fuehrt zur Einrichtungsseite
  server.on("/", handleSetupRoot);
  server.on("/save", HTTP_POST, handleSetupSave);
  // Handys pruefen beim Verbinden bestimmte Adressen. Alle bekommen eine Umleitung
  // zur Einrichtungsseite, damit sich die Seite moeglichst von selbst oeffnet.
  const char* probes[] = {"/generate_204", "/gen_204", "/hotspot-detect.html", "/library/test/success.html",
                          "/connecttest.txt", "/ncsi.txt", "/redirect", "/canonical.html", "/success.txt"};
  for (const char* pr : probes) server.on(pr, redirectToSetup);
  server.onNotFound(redirectToSetup);
  server.begin();
}

void drawSetup() {
  canvas.fillSprite(TFT_BLACK);
  canvas.setFont(FONT_S);
  canvas.setTextColor(BRO_CYAN);
  canvas.drawString("BRO AI 2", 8, 5);
  canvas.drawFastHLine(0, 24, W, 0x2945);

  canvas.setFont(FONT_M);
  canvas.setTextColor(TFT_WHITE);
  textCenter("WLAN einrichten", 34);

  // QR-Code: mit der Handy-Kamera scannen = mit dem Einrichtungs-WLAN verbinden
  rr(60, 62, 120, 120, 8, TFT_WHITE);
  canvas.qrcode("WIFI:T:nopass;S:BRO-AI-2-Setup;;", 66, 68, 108);

  canvas.setFont(FONT_S);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString("1. Handy mit diesem WLAN", 10, 194);
  canvas.drawString("    verbinden (QR scannen):", 10, 212);
  canvas.setTextColor(BRO_CYAN);
  textCenter(SETUP_AP, 232);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString("2. Seite öffnet sich, sonst", 10, 256);
  canvas.drawString("    im Browser: 192.168.4.1", 10, 274);
  canvas.drawString("3. WLAN, Passwort, Stadt", 10, 292);
  canvas.pushSprite(0, 0);
}

// ---------- Schnittstelle im Heimnetz ----------

bool tokenOk() {
  if (pairedToken.length() == 0 || server.arg("token") != pairedToken) {
    sendJson(403, "{\"error\":\"nicht gekoppelt\"}");
    return false;
  }
  pcLastSeen = millis();
  return true;
}

void handleInfo() {
  String b = "{\"name\":\"BRO AI 2\",\"host\":\"";
  b += HOSTNAME;
  b += "\",\"version\":\"";
  b += FW_VERSION;
  b += "\",\"paired\":";
  b += pairedToken.length() ? "true" : "false";
  b += ",\"pc\":\"" + jsonEscape(pairedName) + "\",\"online\":";
  b += laptopOnline() ? "true" : "false";
  b += ",\"mode\":\"" + pcMode + "\",\"ota\":true,\"smart\":true,\"pcinfo\":true";
  if (batPresent()) b += ",\"battery\":" + String(batPercent()) + ",\"charging\":" + (batCharging ? "true" : "false");
  b += "}";
  sendJson(200, b);
}

void handlePair() {
  uint32_t now = millis();
  if ((pairPending && now < pairUntil) || updAskPending) {
    sendJson(409, "{\"state\":\"busy\"}");
    return;
  }
  String n = server.arg("name");
  n.trim();
  if (n.length() == 0) n = "Laptop";
  if (n.length() > 24) n = n.substring(0, 24);
  String nonce = server.arg("nonce");
  if (nonce.length() < 6) {
    sendJson(400, "{\"error\":\"nonce fehlt\"}");
    return;
  }
  pairPending = true;
  pairResultState = 0;
  pairName = n;
  pairNonce = nonce;
  pairUntil = now + 60000;
  wakeUntil = now + 60000;   // auch nachts hell, damit man es sieht
  nextFrame = 0;
  sendJson(202, "{\"state\":\"waiting\"}");
}

void handlePairStatus() {
  String nonce = server.arg("nonce");
  if (nonce.length() && nonce == pairResultNonce) {
    if (pairResultState == 1) {
      String b = "{\"state\":\"accepted\",\"token\":\"" + pairResultToken + "\"}";
      pairResultNonce = "";   // Schluessel nur einmal herausgeben
      pairResultToken = "";
      sendJson(200, b);
      return;
    }
    if (pairResultState == 2) {
      pairResultNonce = "";
      sendJson(200, "{\"state\":\"denied\"}");
      return;
    }
  }
  if (pairPending && nonce == pairNonce) {
    sendJson(200, "{\"state\":\"waiting\"}");
    return;
  }
  sendJson(200, "{\"state\":\"none\"}");
}

void finishPairing(bool yes) {
  pairResultNonce = pairNonce;
  pairPending = false;
  if (yes) {
    char tok[33];
    for (int i = 0; i < 4; i++) sprintf(tok + i * 8, "%08lx", (unsigned long)esp_random());
    pairedToken = tok;
    pairedName = pairName;
    prefs.putString("token", pairedToken);
    prefs.putString("pcname", pairedName);
    pairResultToken = pairedToken;
    pairResultState = 1;
    pcLastSeen = millis();
    pcMode = "active";
    happyUntil = millis() + 2500;
    sayText = "Hallo " + pairedName + "!";
    sayUntil = millis() + 4000;
  } else {
    pairResultState = 2;
  }
  nextFrame = 0;
}

void handleState() {
  if (!tokenOk()) return;
  String m = server.arg("mode");
  if (m != "active" && m != "look" && m != "idle" && m != "sleep" && m != "break" && m != "angry" && m != "shutdown") {
    sendJson(400, "{\"error\":\"mode: active, look, idle, sleep, break, angry oder shutdown\"}");
    return;
  }
  if (server.hasArg("work")) workMin = server.arg("work").toInt();
  if (server.hasArg("limit") && server.arg("limit").toInt() > 0) workLimit = server.arg("limit").toInt();
  uint32_t now = millis();
  bool wasAwake = pcMode == "active" || pcMode == "look" || pcMode == "angry";
  if (m == "break") {
    // zurueck nach langer Pause: freuen und begruessen, dann normal weiter
    m = "active";
    happyUntil = now + 3000;
    sayText = "Da bist du ja wieder!";
    sayUntil = now + 6000;
    wasAwake = false;
  }
  if (m == "angry" && pcMode != "angry") {
    sayText = String("Schon ") + (workLimit / 60) + " Stunden! Mach mal Pause";
    if (workLimit % 60) sayText = String("Schon ") + workLimit + " Minuten! Mach mal Pause";
    sayUntil = now + 8000;
    nextNag = now + 300000;            // alle 5 Minuten erinnern
  }
  if ((m == "active" || m == "look" || m == "angry") && !wasAwake) wakeUntil = now + 120000;
  if (m == "shutdown" || m == "sleep") wakeUntil = 0;   // sofort schlafen (antippen weckt ihn kurz)
  pcMode = m;
  nextFrame = 0;
  sendJson(200, "{\"ok\":true}");
}

void handleSay() {
  if (!tokenOk()) return;
  String t = server.arg("text");
  t.trim();
  if (t.length() > 60) t = t.substring(0, 60);
  sayText = t;
  sayUntil = millis() + 7000;
  wakeUntil = millis() + 10000;
  nextFrame = 0;
  sendJson(200, "{\"ok\":true}");
}

// 2.0: Werte vom Laptop fuer PC-Info
void handlePc() {
  if (!tokenOk()) return;
  auto num = [](const char* k, int def) { return server.hasArg(k) ? server.arg(k).toInt() : def; };
  pcCpu = num("cpu", -1);
  pcRam = num("ram", -1);
  pcDisk = num("disk", -1);
  pcBat = num("bat", -1);
  pcAc = num("ac", 0) == 1;
  pcUpMin = num("upt", -1);
  pcDown = server.hasArg("down") ? server.arg("down").toFloat() : 0;
  pcUp = server.hasArg("up") ? server.arg("up").toFloat() : 0;
  pcInfoAt = millis();
  if (screen == SCR_PC) nextFrame = 0;
  // "fast": PC-Info ist gerade offen -> Connect schickt oefter
  sendJson(200, screen == SCR_PC ? "{\"ok\":true,\"fast\":true}" : "{\"ok\":true,\"fast\":false}");
}

void unpair() {
  pairedToken = "";
  pairedName = "";
  pcMode = "";
  pcLastSeen = 0;
  prefs.remove("token");
  prefs.remove("pcname");
}

void handleUnpair() {
  if (!tokenOk()) return;
  unpair();
  sendJson(200, "{\"ok\":true}");
}

// Test- und Steuerseite im Browser: http://bro-ai-2.local
const char CONTROL_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset=utf-8><title>BRO AI 2</title>%STYLE%</head><body>
<h1>BRO AI 2</h1><p id=info class=k>...</p><p id=msg></p>
<div id=pair><button onclick=pair()>Mit diesem Gerät koppeln</button></div>
<div id=ctl hidden>
<label>Laptop-Zustand (Test)</label>
<button onclick="mode('active')">Aktiv</button><button class=grau onclick="mode('idle')">Pause</button><button class=grau onclick="mode('shutdown')">Herunterfahren</button>
<label>Sprechblase</label><input id=t maxlength=60 placeholder="Text für BRO"><button onclick=say()>Senden</button>
<button class=grau onclick=unpair()>Entkoppeln</button></div>
<p><a href=/update style="color:#00e5ff">Firmware-Update</a></p>
<script>
let tok=localStorage.broTok||'';
const $=id=>document.getElementById(id);
async function j(u){let r=await fetch(u);return r.json()}
function msg(t){$('msg').textContent=t}
async function info(){let i=await j('/api/info');$('info').textContent='Version '+i.version+' · '+(i.paired?'gekoppelt mit '+i.pc:'nicht gekoppelt');$('ctl').hidden=!tok;$('pair').hidden=!!tok}
async function pair(){let name=prompt('Name für dieses Gerät','Handy');if(!name)return;let n=Math.random().toString(36).slice(2,12);
 let r=await j('/api/pair?name='+encodeURIComponent(name)+'&nonce='+n);if(r.state!='waiting'){msg('Gerade besetzt, gleich nochmal versuchen.');return}
 msg('Bitte auf BRO "Ja" tippen ...');
 for(let k=0;k<65;k++){await new Promise(z=>setTimeout(z,1000));let s=await j('/api/pair/status?nonce='+n);
  if(s.state=='accepted'){tok=s.token;localStorage.broTok=tok;msg('Gekoppelt!');info();return}
  if(s.state=='denied'||s.state=='none'){msg('Nicht gekoppelt.');return}}
 msg('Zeit abgelaufen.')}
async function call(u){let r=await j(u+(u.includes('?')?'&':'?')+'token='+tok);if(r.error){tok='';localStorage.removeItem('broTok');msg('Nicht mehr gekoppelt.')}else msg('OK');info()}
function mode(m){call('/api/state?mode='+m)}
function say(){call('/api/say?text='+encodeURIComponent($('t').value))}
async function unpair(){await call('/api/unpair');tok='';localStorage.removeItem('broTok');info()}
info();
</script></body></html>)rawliteral";

void handleControlPage() {
  String p = FPSTR(CONTROL_PAGE);
  p.replace("%STYLE%", FPSTR(PAGE_STYLE));
  server.send(200, "text/html; charset=utf-8", p);
}

// =================================
// UPDATE UEBERS WLAN (neue Firmware ohne USB-Kabel)
// =================================
// Zwei Wege:
//   1. BRO AI Connect schickt die Datei (mit dem Kopplungs-Schluessel)
//   2. Browser: http://bro-ai-2.local/update -> "Update erlauben" -> auf BRO "Ja" -> .bin hochladen
// Bricht das Hochladen ab, bleibt die alte Version einfach drauf.


void drawUpdateScreen(int pct, const char* line) {
  canvas.fillSprite(TFT_BLACK);
  canvas.setFont(FONT_S);
  canvas.setTextColor(BRO_CYAN);
  canvas.drawString("BRO AI 2", 8, 5);
  canvas.drawFastHLine(0, 24, W, 0x2945);
  canvas.setFont(FONT_M);
  canvas.setTextColor(BRO_CYAN);
  textCenter("Update läuft", 110);
  canvas.drawRoundRect(20, 160, 200, 16, 8, 0x4208);
  if (pct > 0) rr(20, 160, 4 + pct * 196 / 100, 16, 8, BRO_CYAN);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d %%", pct);
  canvas.setTextColor(TFT_WHITE);
  textCenter(buf, 186);
  canvas.setFont(FONT_S);
  canvas.setTextColor(TFT_LIGHTGREY);
  textCenter(line, 226);
  canvas.pushSprite(0, 0);
}

void handleUpdateRequest() {
  uint32_t now = millis();
  if ((updAskPending && now < updAskUntil) || pairPending) {
    sendJson(409, "{\"state\":\"busy\"}");
    return;
  }
  String nonce = server.arg("nonce");
  if (nonce.length() < 6) {
    sendJson(400, "{\"error\":\"nonce fehlt\"}");
    return;
  }
  updAskPending = true;
  updResultState = 0;
  updNonce = nonce;
  updAskUntil = now + 60000;
  wakeUntil = now + 60000;
  nextFrame = 0;
  sendJson(202, "{\"state\":\"waiting\"}");
}

void handleUpdateStatus() {
  String nonce = server.arg("nonce");
  if (nonce.length() && nonce == updResultNonce) {
    if (updResultState == 1) {
      String b = "{\"state\":\"accepted\",\"key\":\"" + updKey + "\"}";
      updResultNonce = "";
      sendJson(200, b);
      return;
    }
    if (updResultState == 2) {
      updResultNonce = "";
      sendJson(200, "{\"state\":\"denied\"}");
      return;
    }
  }
  if (updAskPending && nonce == updNonce) {
    sendJson(200, "{\"state\":\"waiting\"}");
    return;
  }
  sendJson(200, "{\"state\":\"none\"}");
}

void finishUpdAsk(bool yes) {
  updResultNonce = updNonce;
  updAskPending = false;
  if (yes) {
    char k[17];
    for (int i = 0; i < 2; i++) sprintf(k + i * 8, "%08lx", (unsigned long)esp_random());
    updKey = k;
    updKeyUntil = millis() + 300000;    // 5 Minuten Zeit zum Hochladen
    updResultState = 1;
  } else {
    updResultState = 2;
  }
  nextFrame = 0;
}

// wird fuer jedes Stueck der hochgeladenen Datei aufgerufen
void handleUpdateUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    bool byToken = pairedToken.length() > 0 && server.arg("token") == pairedToken;
    bool byKey = updKey.length() > 0 && server.arg("key") == updKey && millis() < updKeyUntil;
    updAllowed = byToken || byKey;
    updOk = false;
    updError = "";
    if (!updAllowed) {
      updError = "nicht erlaubt";
      return;
    }
    if (byToken) pcLastSeen = millis();
    updTotal = server.arg("size").toInt();
    updDone = 0;
    updLastPct = -1;
    Serial.println("[BRO] Update startet");
    drawUpdateScreen(0, "Bitte nicht ausschalten!");
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      updError = "kein Platz fuer das Update";
      updAllowed = false;
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!updAllowed) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      updError = "Datei passt nicht (keine BRO-Firmware?)";
      updAllowed = false;
      Update.abort();
      return;
    }
    updDone += up.currentSize;
    if (updTotal > 0) {
      int pct = (int)(updDone * 100 / updTotal);
      if (pct > 100) pct = 100;
      if (pct / 2 != updLastPct / 2) {
        updLastPct = pct;
        drawUpdateScreen(pct, "Bitte nicht ausschalten!");
      }
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!updAllowed) return;
    if (Update.end(true)) {
      updOk = true;
      drawUpdateScreen(100, "Fertig! BRO startet neu ...");
    } else {
      updError = "Datei fehlerhaft";
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (updAllowed) Update.abort();
    updAllowed = false;
    updError = "Hochladen abgebrochen";
  }
}

// wird aufgerufen, wenn die Datei komplett da ist
void handleUpdateDone() {
  if (updOk) {
    prefs.putString("prevver", FW_VERSION);   // nach dem Neustart: "Update fertig" zeigen
    updKey = "";
    sendJson(200, "{\"ok\":true}");
    restartAt = millis() + 1500;
  } else {
    if (updError.length() == 0) updError = "keine Datei";
    sendJson(updError == "nicht erlaubt" ? 403 : 500, "{\"error\":\"" + jsonEscape(updError) + "\"}");
    if (updError != "nicht erlaubt") {
      sayText = "Update fehlgeschlagen";
      sayUntil = millis() + 6000;
    }
    tft.fillScreen(TFT_BLACK);
    nextFrame = 0;
  }
}

const char UPDATE_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset=utf-8><title>BRO AI 2 Update</title>%STYLE%</head><body>
<h1>BRO AI 2 Update</h1><p class=k>Installiert: Version %VER%</p><p id=msg></p>
<div id=s1><button onclick=ask()>Update erlauben</button><p class=k>BRO fragt dann auf dem Display nach.</p></div>
<div id=s2 hidden><label>Firmware-Datei (.bin)</label><input type=file id=f accept=.bin><button onclick=up()>Hochladen</button>
<progress id=p max=100 value=0 style="width:100%;height:22px;margin-top:14px"></progress></div>
<p><a href=/ style="color:#00e5ff">Zurück</a></p>
<script>
let key='';
const $=id=>document.getElementById(id);
function msg(t){$('msg').textContent=t}
async function j(u){let r=await fetch(u);return r.json()}
async function ask(){let n=Math.random().toString(36).slice(2,12);let r=await j('/api/update/request?nonce='+n);
 if(r.state!='waiting'){msg('Gerade besetzt, gleich nochmal versuchen.');return}
 msg('Bitte auf BRO "Ja" tippen ...');
 for(let k=0;k<65;k++){await new Promise(z=>setTimeout(z,1000));let s=await j('/api/update/status?nonce='+n);
  if(s.state=='accepted'){key=s.key;$('s1').hidden=true;$('s2').hidden=false;msg('Erlaubt für 5 Minuten. Jetzt die .bin-Datei auswählen.');return}
  if(s.state=='denied'||s.state=='none'){msg('Nicht erlaubt.');return}}
 msg('Zeit abgelaufen.')}
function up(){let f=$('f').files[0];if(!f){msg('Bitte zuerst die .bin-Datei auswählen.');return}
 let fd=new FormData();fd.append('firmware',f,f.name);let x=new XMLHttpRequest();
 x.open('POST','/api/update?key='+key+'&size='+f.size);
 x.upload.onprogress=e=>{if(e.lengthComputable)$('p').value=e.loaded*100/e.total};
 x.onload=()=>{if(x.status==200)msg('Fertig! BRO startet neu. In 20 Sekunden ist er wieder da.');else msg('Fehler: '+x.responseText)};
 x.onerror=()=>msg('Verbindung abgebrochen.');
 x.send(fd);msg('Lädt hoch ... bitte nicht ausschalten!')}
</script></body></html>)rawliteral";

void handleUpdatePage() {
  String p = FPSTR(UPDATE_PAGE);
  p.replace("%STYLE%", FPSTR(PAGE_STYLE));
  p.replace("%VER%", FW_VERSION);
  server.send(200, "text/html; charset=utf-8", p);
}


void startApi() {
  server.on("/", handleControlPage);
  server.on("/api/info", handleInfo);
  server.on("/api/pair", handlePair);
  server.on("/api/pair/status", handlePairStatus);
  server.on("/api/state", handleState);
  server.on("/api/say", handleSay);
  server.on("/api/pc", handlePc);
  server.on("/api/unpair", handleUnpair);
  server.on("/update", handleUpdatePage);
  server.on("/api/update/request", handleUpdateRequest);
  server.on("/api/update/status", handleUpdateStatus);
  server.on("/api/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.onNotFound([]() { sendJson(404, "{\"error\":\"unbekannt\"}"); });
  server.begin();
}

// Name im Netz (bro-ai-2.local) starten, sobald das WLAN da ist
void updateNetwork() {
  bool on = WiFi.status() == WL_CONNECTED;
  if (on && !mdnsStarted) {
    if (MDNS.begin(HOSTNAME)) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("broai", "tcp", 80);          // daran erkennt BRO AI Connect den BRO
      MDNS.addServiceTxt("broai", "tcp", "model", "bro-ai-2");
      MDNS.addServiceTxt("broai", "tcp", "version", FW_VERSION);
      mdnsStarted = true;
    }
  }
  if (!on && mdnsStarted) {
    MDNS.end();
    mdnsStarted = false;
  }
  if (pairPending && millis() >= pairUntil) finishPairing(false);   // niemand hat getippt
  if (updAskPending && millis() >= updAskUntil) finishUpdAsk(false);
}

// ---------- Einblendungen ueber jedem Bildschirm ----------

void drawLaptopIcon(int x, int y, uint16_t c) {
  canvas.drawRoundRect(x + 2, y, 14, 9, 2, c);
  canvas.fillRect(x, y + 10, 18, 2, c);
}

void drawOverlays() {
  uint32_t now = millis();

  // Sprechblase oben
  if (now < sayUntil && sayText.length()) {
    canvas.setFont(FONT_S);
    int tw = canvas.textWidth(sayText);
    String l1 = sayText, l2 = "";
    if (tw > W - 40) {   // zu lang: an einem Leerzeichen in zwei Zeilen teilen
      int cut = sayText.lastIndexOf(' ', sayText.length() / 2 + 6);
      if (cut < 1) cut = sayText.length() / 2;
      l1 = sayText.substring(0, cut);
      l2 = sayText.substring(cut + 1);
    }
    int h = l2.length() ? 50 : 30;
    rr(10, 30, W - 20, h, 10, TFT_WHITE);
    canvas.fillTriangle(100, 30 + h - 1, 120, 30 + h - 1, 112, 30 + h + 9, TFT_WHITE);
    canvas.setTextColor(TFT_BLACK);
    textCenter(l1.c_str(), 37);
    if (l2.length()) textCenter(l2.c_str(), 57);
  }

  // Fragen mit Ja/Nein
  if (pairPending) drawAskBox("Koppeln?", pairName.c_str(), "möchte sich mit BRO", "verbinden.");
  else if (updAskPending) drawAskBox("Update erlauben?", "Browser", "möchte eine neue", "Firmware aufspielen.");
}

void drawAskBox(const char* title, const char* name, const char* l1, const char* l2) {
  rr(8, 70, W - 16, 190, 14, 0x0841);
  canvas.drawRoundRect(8, 70, W - 16, 190, 14, BRO_CYAN);
  canvas.setFont(FONT_M);
  canvas.setTextColor(BRO_CYAN);
  textCenter(title, 84);
  canvas.setFont(FONT_S);
  canvas.setTextColor(TFT_WHITE);
  textCenter(name, 118);
  canvas.setTextColor(TFT_LIGHTGREY);
  textCenter(l1, 142);
  textCenter(l2, 160);
  rr(24, 200, 88, 44, 10, TFT_GREEN);
  rr(128, 200, 88, 44, 10, 0x4208);
  canvas.setFont(FONT_M);
  canvas.setTextColor(TFT_BLACK);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.drawString("Ja", 68, 222);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString("Nein", 172, 222);
  canvas.setTextDatum(textdatum_t::top_left);
}

// Antippen waehrend der Koppeln-Frage: true = Tipp wurde verbraucht
bool pairTap(int x, int y) {
  if (!pairPending && !updAskPending) return false;
  if (y >= 195 && y <= 250) {
    bool yes = x >= 20 && x <= 116, no = x >= 124 && x <= 220;
    if (yes || no) {
      if (pairPending) finishPairing(yes);
      else finishUpdAsk(yes);
    }
  }
  return true;
}


// =================================
// EINSTELLUNGEN (5. Bildschirm)
// =================================

int confirmWhat = 0;          // 1 = Entkoppeln, 2 = WLAN neu
uint32_t confirmUntil = 0;
int settingsPage = 0;         // 0 = Einstellungen, 1 = Verbindung, 2 = Farben

void drawSettingsButton(int y, const char* text, bool warn) {
  rr(16, y, W - 32, 34, 10, warn ? TFT_RED : 0x2945);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextDatum(textdatum_t::middle_center);
  canvas.drawString(text, W / 2, y + 17);
  canvas.setTextDatum(textdatum_t::top_left);
}

// Helligkeit in Prozent (10 % Schritte), 255 = 100 %
int brightPct(int v) { return (v * 100 + 127) / 255; }

// eine Zeile mit [-]  Balken  [+]
void drawBrightRow(int y, const char* label, int value) {
  canvas.setFont(FONT_S);
  int pct = brightPct(value);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d %%", pct);
  canvas.setTextColor(0x8C71);
  canvas.drawString(label, 12, y);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextDatum(textdatum_t::top_right);
  canvas.drawString(buf, 228, y);
  canvas.setTextDatum(textdatum_t::top_left);
  int by = y + 22;
  rr(12, by, 44, 36, 10, 0x2945);
  rr(184, by, 44, 36, 10, 0x2945);
  canvas.fillRect(25, by + 16, 18, 4, TFT_WHITE);                 // -
  canvas.fillRect(197, by + 16, 18, 4, TFT_WHITE);                // +
  canvas.fillRect(204, by + 9, 4, 18, TFT_WHITE);
  canvas.drawRoundRect(64, by + 8, 112, 20, 10, 0x4208);
  rr(64, by + 8, 12 + pct, 20, 10, BRO_CYAN);
}

// eine Zeile mit drei Farbfeldern, das gewaehlte hat einen Rahmen
void drawColorRow(int y, const char* label, int sel) {
  canvas.setFont(FONT_S);
  canvas.setTextColor(0x8C71);
  canvas.drawString(label, 12, y);
  canvas.setTextDatum(textdatum_t::top_center);
  for (int i = 0; i < COLOR_COUNT; i++) {
    int x = 16 + i * 72;
    int by = y + 26;
    if (i == sel) {
      rr(x - 4, by - 4, 64 + 8, 48 + 8, 14, TFT_WHITE);
      rr(x - 2, by - 2, 64 + 4, 48 + 4, 12, TFT_BLACK);
    }
    rr(x, by, 64, 48, 10, COLORS[i]);
    canvas.setTextColor(i == sel ? TFT_WHITE : 0x8C71);
    canvas.drawString(COLOR_NAMES[i], x + 32, by + 56);
  }
  canvas.setTextDatum(textdatum_t::top_left);
}

void drawSettings() {
  canvas.fillSprite(TFT_BLACK);
  if (millis() > confirmUntil) confirmWhat = 0;

  if (settingsPage == 0) {
    drawHeader("< Einstellungen");
    drawBrightRow(34, "Helligkeit tagsüber", brightDay);
    drawBrightRow(104, "Abends (Laptop an)", brightLate);
    canvas.setFont(FONT_S);
    drawSettingsButton(178, "Farben  >", false);
    drawSettingsButton(220, "Verbindung  >", false);
    canvas.setTextColor(0x8C71);
    String info = String("BRO AI 2 v") + FW_VERSION;
    if (batPresent()) info = String("v") + FW_VERSION + "     Akku " + batPercent() + " %" + (batCharging ? " (lädt)" : "");
    textCenter(info.c_str(), 268);
    show();
    return;
  }

  if (settingsPage == 2) {
    drawHeader("< Farben");
    drawColorRow(40, "Augen", eyeIdx);
    drawColorRow(150, "Akzente (Schrift, Balken)", accIdx);
    show();
    return;
  }

  // Untermenue "Verbindung"
  drawHeader("< Verbindung");

  int y = 36;
  auto line = [&](const char* k, const String& v, uint16_t c) {
    canvas.setTextColor(0x8C71);
    canvas.drawString(k, 12, y);
    canvas.setTextColor(c);
    canvas.drawString(v, 12, y + 17);
    y += 35;
  };
  bool on = WiFi.status() == WL_CONNECTED;
  line("Name im Netz", String(HOSTNAME) + ".local", BRO_CYAN);
  line("WLAN", wifiSsid, on ? TFT_WHITE : TFT_RED);
  line("IP-Adresse", on ? WiFi.localIP().toString() : String("nicht verbunden"), on ? TFT_WHITE : TFT_RED);
  String lap = "nicht gekoppelt";
  uint16_t lc = TFT_LIGHTGREY;
  if (pairedToken.length()) {
    lap = pairedName + (laptopOnline() ? "  (online)" : "  (offline)");
    lc = laptopOnline() ? TFT_GREEN : TFT_LIGHTGREY;
  }
  line("Laptop", lap, lc);
  // 1.5: Messwerte vom Akku-Anschluss (zum Pruefen mit und ohne Akku)
  char bm[40];
  snprintf(bm, sizeof(bm), "v%s   Akku %.2f V  +-%.2f", FW_VERSION, batVolt, batSpreadMax);
  line("Version / Akku-Messung", String(bm), batPresent() ? TFT_WHITE : TFT_ORANGE);

  if (pairedToken.length()) drawSettingsButton(214, confirmWhat == 1 ? "Sicher? Nochmal tippen" : "Entkoppeln", confirmWhat == 1);
  drawSettingsButton(256, confirmWhat == 2 ? "Sicher? Nochmal tippen" : "WLAN neu einrichten", confirmWhat == 2);
  show();
}

// Helligkeit aendern, speichern und sofort anzeigen
void changeBright(int& value, int dir, const char* key) {
  int pct = brightPct(value) / 10 * 10 + dir * 10;
  if (pct < 10) pct = 10;
  if (pct > 100) pct = 100;
  value = pct * 255 / 100;
  prefs.putInt(key, value);
  previewBright = value;               // 3 Sekunden lang genau diese Helligkeit zeigen
  previewUntil = millis() + 3000;
}

void settingsTap(int x, int y) {
  uint32_t now = millis();
  if (settingsPage == 0) {
    bool minus = x < 70, plus = x > 170;
    if (y >= 52 && y <= 96 && (minus || plus)) changeBright(brightDay, plus ? 1 : -1, "bday");
    else if (y >= 122 && y <= 166 && (minus || plus)) {
      changeBright(brightLate, plus ? 1 : -1, "blate");
    }
    else if (y >= 174 && y <= 214) settingsPage = 2;
    else if (y >= 216 && y <= 256) { settingsPage = 1; confirmWhat = 0; }
    nextFrame = 0;
    return;
  }
  if (y < 34 && x < 130) { settingsPage = 0; nextFrame = 0; return; }   // "<" = zurueck
  if (settingsPage == 2) {
    int i = (x - 8) / 72;
    if (i < 0) i = 0;
    if (i >= COLOR_COUNT) i = COLOR_COUNT - 1;
    if (y >= 60 && y <= 140) { eyeIdx = i; prefs.putInt("ceye", eyeIdx); }
    else if (y >= 170 && y <= 250) { accIdx = i; prefs.putInt("cacc", accIdx); }
    setColors();
    nextFrame = 0;
    return;
  }
  if (pairedToken.length() && y >= 210 && y <= 252) {
    if (confirmWhat == 1 && now < confirmUntil) { unpair(); confirmWhat = 0; }
    else { confirmWhat = 1; confirmUntil = now + 3000; }
  } else if (y >= 253 && y <= 296) {
    if (confirmWhat == 2 && now < confirmUntil) resetWifi();
    else { confirmWhat = 2; confirmUntil = now + 3000; }
  }
  nextFrame = 0;
}

void resetWifi() {
  prefs.remove("ssid");
  prefs.remove("pass");
  canvas.fillSprite(TFT_BLACK);
  canvas.setFont(FONT_M);
  canvas.setTextColor(BRO_CYAN);
  textCenter("WLAN wird neu", 130);
  textCenter("eingerichtet ...", 156);
  canvas.pushSprite(0, 0);
  delay(1200);
  ESP.restart();
}


// =================================
// 2.0: MENUE MIT APPS
// =================================

struct AppTile { Screen s; const char* name; };
const AppTile APPS[6] = {
  {SCR_CLOCK, "Uhr"}, {SCR_WEATHER, "Wetter"}, {SCR_CAL, "Kalender"},
  {SCR_PC, "PC-Info"}, {SCR_SETTINGS, "Einstellungen"}, {SCR_FACE, "Gesicht"},
};
const uint16_t TILE_BG = 0x18E3;

void tileRect(int i, int& x, int& y, int& w, int& h) {
  w = 106; h = 86;
  x = 10 + (i % 2) * 114;
  y = 34 + (i / 2) * 94;
}

void drawAppIcon(Screen s, int cx, int cy) {
  switch (s) {
    case SCR_CLOCK:
      canvas.fillSmoothCircle(cx, cy, 19, BRO_CYAN);
      canvas.fillSmoothCircle(cx, cy, 15, TILE_BG);
      canvas.drawWideLine(cx, cy, cx, cy - 10, 2, TFT_WHITE);
      canvas.drawWideLine(cx, cy, cx + 8, cy + 3, 2, TFT_WHITE);
      canvas.fillSmoothCircle(cx, cy, 3, BRO_CYAN);
      break;
    case SCR_WEATHER:
      drawWeatherIcon(2, cx, cy, 0.9f);
      break;
    case SCR_CAL:
      rr(cx - 19, cy - 17, 38, 34, 6, 0xDEFB);
      rr(cx - 19, cy - 17, 38, 12, 6, BRO_CYAN);
      canvas.fillRect(cx - 19, cy - 10, 38, 5, BRO_CYAN);
      for (int r = 0; r < 3; r++)
        for (int c = 0; c < 4; c++) canvas.fillRect(cx - 13 + c * 7, cy - 1 + r * 6, 4, 4, r == 1 && c == 2 ? BRO_CYAN : TILE_BG);
      break;
    case SCR_PC:
      rr(cx - 21, cy - 18, 42, 28, 4, BRO_CYAN);
      rr(cx - 18, cy - 15, 36, 22, 2, TILE_BG);
      for (int i = 0; i < 4; i++) {
        int bh = 6 + (i * 7) % 15;
        canvas.fillRect(cx - 13 + i * 7, cy + 4 - bh, 5, bh, TFT_WHITE);
      }
      canvas.fillRect(cx - 3, cy + 10, 6, 5, BRO_CYAN);
      rr(cx - 12, cy + 15, 24, 4, 2, BRO_CYAN);
      break;
    case SCR_SETTINGS:
      for (int i = 0; i < 8; i++) {
        float a = i * 45 * DEG_TO_RAD;
        canvas.fillSmoothCircle(cx + cosf(a) * 15, cy + sinf(a) * 15, 5, BRO_CYAN);
      }
      canvas.fillSmoothCircle(cx, cy, 15, BRO_CYAN);
      canvas.fillSmoothCircle(cx, cy, 6, TILE_BG);
      break;
    default:   // Gesicht: zwei Augen
      rr(cx - 17, cy - 15, 13, 28, 6, BRO_EYES);
      rr(cx + 4, cy - 15, 13, 28, 6, BRO_EYES);
      canvas.fillSmoothCircle(cx - 10, cy + 1, 4, TILE_BG);
      canvas.fillSmoothCircle(cx + 11, cy + 1, 4, TILE_BG);
      break;
  }
}

void drawMenu() {
  canvas.fillSprite(TFT_BLACK);
  drawHeader("Menü");
  for (int i = 0; i < 6; i++) {
    int x, y, w, h;
    tileRect(i, x, y, w, h);
    rr(x, y, w, h, 14, TILE_BG);
    drawAppIcon(APPS[i].s, x + w / 2, y + 33);
    canvas.setFont(FONT_S);
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextDatum(textdatum_t::top_center);
    canvas.drawString(APPS[i].name, x + w / 2, y + h - 24);
    canvas.setTextDatum(textdatum_t::top_left);
  }
  show();
}


// =================================
// 2.0: PC-INFO
// =================================

String speedText(float kb) {
  char b[16];
  if (kb < 1000) snprintf(b, sizeof(b), "%d kB/s", (int)(kb + 0.5f));
  else snprintf(b, sizeof(b), "%.1f MB/s", kb / 1000.0f);
  return String(b);
}

// Zeile mit Name, Prozent rechts und Balken darunter
void drawPcBar(int y, const char* label, int pct, const String& value, bool lowIsBad) {
  canvas.setFont(FONT_S);
  canvas.setTextColor(0x8C71);
  canvas.drawString(label, 12, y);
  canvas.setTextColor(TFT_WHITE);
  canvas.setTextDatum(textdatum_t::top_right);
  canvas.drawString(value, W - 12, y);
  canvas.setTextDatum(textdatum_t::top_left);
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  uint16_t c = BRO_CYAN;
  if (lowIsBad) { if (pct <= 15) c = TFT_RED; else if (pct <= 30) c = TFT_ORANGE; }
  else { if (pct >= 90) c = TFT_RED; else if (pct >= 75) c = TFT_ORANGE; }
  rr(12, y + 22, W - 24, 12, 6, 0x2124);
  rr(12, y + 22, 12 + pct * (W - 36) / 100, 12, 6, c);
}

void drawPc() {
  canvas.fillSprite(TFT_BLACK);
  drawHeader("< PC-Info");
  bool fresh = pcInfoAt && millis() - pcInfoAt < 20000;
  if (!fresh) {
    drawAppIcon(SCR_PC, W / 2, 110);
    canvas.setFont(FONT_M);
    canvas.setTextColor(TFT_WHITE);
    textCenter("Keine Daten", 150);
    canvas.setFont(FONT_S);
    canvas.setTextColor(0x8C71);
    if (!pairedToken.length()) {
      textCenter("Erst mit dem Laptop koppeln", 186);
    } else {
      textCenter("BRO AI Connect (ab v0.5)", 186);
      textCenter("auf dem Laptop starten", 208);
    }
    show();
    return;
  }
  int y = 34;
  drawPcBar(y, "Prozessor (CPU)", pcCpu, String(pcCpu) + " %", false); y += 50;
  drawPcBar(y, "Arbeitsspeicher", pcRam, String(pcRam) + " %", false); y += 50;
  if (pcDisk >= 0) { drawPcBar(y, "Festplatte C:", pcDisk, String(pcDisk) + " % voll", false); y += 50; }
  if (pcBat >= 0) {
    drawPcBar(y, "Laptop-Akku", pcBat, String(pcBat) + (pcAc ? " % (Strom)" : " %"), true);
    y += 50;
  }
  canvas.setFont(FONT_S);
  canvas.setTextColor(0x8C71);
  canvas.drawString("Netz", 12, y);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(String("rein ") + speedText(pcDown), 12, y + 20);
  canvas.setTextDatum(textdatum_t::top_right);
  canvas.drawString(String("raus ") + speedText(pcUp), W - 12, y + 20);
  canvas.setTextDatum(textdatum_t::top_left);
  if (pcUpMin >= 0 && y + 50 < 300) {
    canvas.setTextColor(0x8C71);
    String s = "Läuft seit ";
    if (pcUpMin >= 1440) s += String(pcUpMin / 1440) + " T ";
    s += String((pcUpMin / 60) % 24) + " Std " + String(pcUpMin % 60) + " Min";
    textCenter(s.c_str(), y + 50);
  }
  show();
}


// =================================
// KNOPF
// =================================

void openScreen(Screen s, int dir);

// 2.0: BOOT kurz = eine Ebene zurueck (App -> Menue -> Gesicht), am Gesicht = Menue
void onClick() {
  if (screen == SCR_FACE) openScreen(SCR_MENU, 1);
  else if (screen == SCR_MENU) openScreen(SCR_FACE, -1);
  else openScreen(SCR_MENU, -1);
}

void onLong() {
  screen = SCR_FACE;
  wakeUntil = millis() + 60000;
  happyUntil = millis() + 2000;   // freut sich, dass man ihn beachtet
}

void updateButton() {

  uint32_t now = millis();
  bool down = digitalRead(BTN_PIN) == LOW;

  if (down && !btnDown) {
    btnDown = true;
    btnDownAt = now;
    btnLongDone = false;
  } else if (down && btnDown && now - btnDownAt > 6000) {
    resetWifi();                       // 6 Sekunden gehalten: WLAN neu einrichten
  } else if (down && btnDown && !btnLongDone && now - btnDownAt > 800) {
    btnLongDone = true;
    onLong();
  } else if (!down && btnDown) {
    btnDown = false;
    if (!btnLongDone && now - btnDownAt > 30) onClick();   // 30 ms gegen Prellen
  }
}


// =================================
// TOUCH
// =================================

// 2.0: zu einem Bildschirm wechseln (dir 1 = neues Bild kommt von rechts, -1 = von links)
void openScreen(Screen s, int dir) {
  // letztes Bild merken, dann gleitet es beim Wechsel zur Seite
  if (prevFrame.getBuffer() && canvas.getBuffer()) {
    memcpy(prevFrame.getBuffer(), canvas.getBuffer(), (size_t)W * H * (canvas.getColorDepth() / 8));
    animStart = millis();
    animDir = dir;
  }
  screen = s;
  settingsPage = 0;               // Einstellungen beginnen immer auf der ersten Seite
  confirmWhat = 0;
  menuAt = millis();
  if (s == SCR_FACE) happyUntil = millis() + 1500;   // freut sich, wenn man zurueckkommt
  wakeUntil = millis() + 60000;   // nachts: 1 Minute wach und hell
  nextFrame = 0;                  // sofort neu malen
}

void onTap(int x, int y) {
  bool wasSleeping = broSleeping();
  wakeUntil = millis() + 60000;
  if (pairTap(x, y)) return;        // Koppeln-Frage ist offen

  if (screen == SCR_FACE) {
    if (wasSleeping) {              // schlafender BRO: erst mal nur aufwachen
      happyUntil = millis() + 2000;
      nextFrame = 0;
      return;
    }
    openScreen(SCR_MENU, 1);        // Gesicht antippen = Menue
    return;
  }

  if (screen == SCR_MENU) {
    menuAt = millis();
    for (int i = 0; i < 6; i++) {
      int tx, ty, tw, th;
      tileRect(i, tx, ty, tw, th);
      if (x >= tx && x < tx + tw && y >= ty && y < ty + th) {
        openScreen(APPS[i].s, APPS[i].s == SCR_FACE ? -1 : 1);
        return;
      }
    }
    return;
  }

  // in einer App: "<" oben links = zurueck ins Menue
  // (in den Unterseiten der Einstellungen erst zurueck zu den Einstellungen)
  bool back = y < 34 && x < 150;
  if (screen == SCR_SETTINGS && settingsPage != 0) { settingsTap(x, y); return; }
  if (back) { openScreen(SCR_MENU, -1); return; }
  if (screen == SCR_SETTINGS) settingsTap(x, y);
}

void updateTouch() {

  int32_t x, y;
  bool down = tft.getTouch(&x, &y);
  uint32_t now = millis();

  if (down) {
    if (!touchDown) {
      touchDown = true;
      touchStartX = x;
      touchStartY = y;
      touchStartAt = now;
    }
    touchLastX = x;
    touchLastY = y;
    return;
  }

  if (!touchDown) return;
  touchDown = false;   // Finger wurde losgelassen

  int dx = touchLastX - touchStartX;
  int dy = touchLastY - touchStartY;

  if (abs(dx) >= SWIPE_MIN && abs(dx) > abs(dy) && !pairPending) {
    // 2.0: Wischen links / rechts ist frei (fuer spaeter)
  } else if (abs(dx) < 20 && abs(dy) < 20 && now - touchStartAt < 600) {
    onTap(touchStartX, touchStartY);
  }
}


// =================================
// START + HAUPTSCHLEIFE
// =================================

void loadFonts() {
  fontS.begin(bro_font_s);
  fontM.begin(bro_font_m);
  fontL.begin(bro_font_l);
  fontXL.begin(bro_font_xl);
  fontXXL.begin(bro_font_xxl);
}

void setup() {

  Serial.begin(115200);
  delay(300);
  Serial.printf("[BRO] Start v%s\n", FW_VERSION);
  pinMode(BTN_PIN, INPUT_PULLUP);

  tft.init();
  Serial.println("[BRO] Display ok");
  tft.setRotation(ROTATION);   // hochkant
  tft.setBrightness(brightDay);
  tft.fillScreen(TFT_BLACK);

  // Bildspeicher: 320 x 240 in Farbe (im PSRAM), sonst mit weniger Farben
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(W, H)) {
    canvas.setPsram(false);
    canvas.setColorDepth(8);
    canvas.createSprite(W, H);
  }
  // zweiter Bildspeicher fuer die Wisch-Animation (wenn kein Platz: ohne Animation)
  prevFrame.setPsram(true);
  prevFrame.setColorDepth(canvas.getColorDepth());
  prevFrame.createSprite(W, H);
  loadFonts();

  tft.setFont(FONT_M);
  tft.setTextColor(BRO_CYAN);
  tft.setTextDatum(textdatum_t::middle_center);
  tft.drawString("BRO AI 2 startet...", W / 2, H / 2);

  // gespeicherte Einstellungen laden
  prefs.begin("broai2", false);
  Serial.println("[BRO] Speicher ok");
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  city = prefs.getString("city", "");
  pairedToken = prefs.getString("token", "");
  pairedName = prefs.getString("pcname", "");
  brightDay = prefs.getInt("bday", brightDay);
  brightLate = prefs.getInt("blate", brightLate);
  eyeIdx = prefs.getInt("ceye", 0);
  accIdx = prefs.getInt("cacc", 0);
  setColors();

  // gerade ein Update gemacht? Dann kurz Bescheid sagen
  if (prefs.getString("prevver", "").length()) {
    prefs.remove("prevver");
    sayText = String("Update fertig: v") + FW_VERSION;
    sayUntil = millis() + 15000;
  }

  WiFi.setHostname(HOSTNAME);
  if (wifiSsid.length() == 0) {
    startSetupMode();        // noch kein WLAN: Einrichtung uebers Handy
    drawSetup();
    Serial.println("[BRO] Einrichtung bereit: WLAN BRO-AI-2-Setup");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  configTzTime(TIMEZONE, "fritz.box", "pool.ntp.org");
  startApi();
  Serial.println("[BRO] Verbinde mit gespeichertem WLAN");

  randomSeed(esp_random());
  nextBlink = millis() + 2000;
  nextHappy = millis() + 20000;
  nextWeather = millis() + 5000;
}

void loop() {

  if (setupMode) {
    dns.processNextRequest();
    server.handleClient();
    delay(2);
    return;
  }

  uint32_t now = millis();
  if (restartAt && now >= restartAt) ESP.restart();   // nach einem Update neu starten
  server.handleClient();
  updateNetwork();
  updateButton();
  updateTouch();
  updateShift();
  updateBattery();

  // Wetter alle 30 Minuten (bei Fehler nach 1 Minute nochmal)
  if (now >= nextWeather && WiFi.status() == WL_CONNECTED) {
    updateWeather();
    nextWeather = now + (weatherOk ? 30UL * 60 * 1000 : 60000);
  }

  // Helligkeit: nachts dunkel (ausser kurz nach Knopfdruck)
  int want = broSleeping() ? BRIGHT_NIGHT : (isNight() && now > wakeUntil ? brightLate : brightDay);
  if (now < previewUntil) want = previewBright;   // gerade in den Einstellungen geaendert
  if (want != curBright) {
    curBright = want;
    tft.setBrightness(want);
  }

  if (now >= nextFrame) {
    // 2.0: Menue nach 30 Sekunden ohne Tippen zu -> zurueck zum Gesicht
    // (2.0.1: millis() statt "now", sonst wurde das Menue sofort wieder geschlossen)
    if (screen == SCR_MENU && millis() - menuAt > 30000) openScreen(SCR_FACE, -1);
    nextFrame = now + (animDir != 0 ? 0 : (screen == SCR_FACE ? 33 : 200));
    switch (screen) {
      case SCR_MENU:    drawMenu();     break;
      case SCR_PC:      drawPc();       break;
      case SCR_FACE:    drawFace();     break;
      case SCR_CLOCK:   drawClock();    break;
      case SCR_WEATHER: drawWeather();  break;
      case SCR_CAL:     drawCalendar(); break;
      case SCR_SETTINGS: drawSettings(); break;
      default: break;
    }
  }

  delay(2);
}
