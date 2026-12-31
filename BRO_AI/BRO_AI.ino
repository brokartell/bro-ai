#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <time.h>
#include <Preferences.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>

// Ton-Baustein (steht ganz oben, damit die Arduino IDE ihn ueberall kennt)
struct Note {
  uint16_t freq;   // 0 = Pause
  uint16_t ms;
};

// =================================
// BRO AI 13.0 - Firmware
// NEU 13.0: WLAN, Passwort und Stadt am Handy eingeben (eigenes WLAN "BRO-AI-Setup", QR-Code),
//           nichts mehr im Code eintragen. Eigener Name im Netz (z. B. bro-ai-3f2a.local),
//           Koppeln mit BRO AI Connect (M5 = Ja, B = Nein), Updates uebers WLAN,
//           sucht dich: Augen links-rechts mit Fragezeichen. Menue Einstellungen: Verbindung,
//           Entkoppeln, WLAN neu. Die alten Befehle (/active, /look ...) gehen weiterhin.
// NEU 12.0: Menue neu: Spiele / Helfer / Einstellungen. Helfer: Wasserwaage, Zaehneputzen (2 min),
//           Trink-Erinnerung (alle 45 min, B = getrunken)
// NEU 11.9: Kartoffel explodiert nicht mehr vorzeitig (darf auch zugeworfen werden);
//           Angeln: Hinweise (warten, zu frueh, zu langsam) unten im Wasser, heller
// NEU 11.8: neues Spiel Angeln (Schwung = auswerfen, bei Biss hochreissen);
//           im Schlaf mit Sprechblase nur 2 Z, damit nichts ueberlappt
// NEU 11.7: zwei neue Spiele: Meteoritenregen (kippen) und Heisse Kartoffel (weitergeben)
// NEU 11.6: Uhr quer wieder mit Sekunden, hochkant ohne Sekunden
// NEU 11.5: Einstellung "Ausrichtung": QUER oder HOCHKANT (USB-C unten).
//           Hochkant gilt fuer Gesicht, Uhr und Wetter; Menue und Spiele bleiben quer.
// NEU 11.4: Im Schlaf keine Reaktionen mehr (Schuetteln, Kopfstand, Klatschen, Laerm);
//           im SOLO-Schlaf weckt ihn nur noch ein Tastendruck
// NEU 11.3: Tagesform (morgens verschlafen, abends muede), Augen rollen beim Kippen,
//           Kitzeln (sanft schuetteln = kichern), auf den Kopf drehen = beschwert sich,
//           lange still = wird schlaefrig (SOLO), Musik erkennen = Augen wippen
// NEU 11.2: Untermenue "Einstellungen" (Desktop, Ton, Mikro, Nachtruhe), Nachtruhe abschaltbar
// NEU 11.1: kein WLAN beim Start (unterwegs) -> nach 10 s SOLO-Modus, WLAN wird spaeter weiter gesucht
// NEU 11.0: AUTOMAT (einarmiger Bandit) im Menue, Muenzen bleiben gespeichert
// NEU 10.9: "Hallo! Ich bin BRO AI", Menue: Wuerfeln, Muenzwurf, Labyrinth,
//           Sprechblasen 3 s laenger, B-Knopf-Klick zaehlt nicht als Klatschen
// NEU 10.8: Gaehnen vor dem Einschlafen, Strecken + Augenreiben beim Aufwachen
// NEU 10.8: Sprechblasen ("Guten Morgen!", "Da bist du ja wieder!", "Huch!" ...)
// NEU 10.8: Labyrinth-Rekorde bleiben nach dem Ausschalten gespeichert
//           (im Labyrinth B lang druecken = alle Rekorde loeschen)
// NEU 10.7: lebendiger!
// NEU 10.7: lebendiger!
//   - Atmen (Augen werden langsam etwas groesser/kleiner), Z's schweben
//   - mehr Augenbewegungen: Seitenblick, Zwinkern, Doppel-Blinzeln, Schielen
//   - Laune: Beschaeftigung macht froh, Ignorieren gelangweilt
//   - Langeweile-Aktionen: pfeifen, umschauen, einnicken, "Spielen?" (B = Ja)
//   - Mikrofon: 1x klatschen = ueberrascht, 2x = freut sich, laut = kneift Augen zu
//   - Menue: Mikro AN/AUS
// NEU 10.6: Labyrinth -> Loecher-Brett (an Loechern vorbei ins Ziel), Muenzwurf
// NEU 10.5: Labyrinth-Steuerung fest eingestellt, B = gleiches Labyrinth nochmal
// NEU 10.4: Kugel-Labyrinth im Menue (Stick kippen, Ball ins gruene Ziel)
// NEU 10.3: Wuerfeln braucht richtiges Schuetteln (mehrere kraeftige Ausschlaege)
// NEU 10.2: MENUE
//   M5 kurz  = blaettern (Gesicht -> Uhr -> Wetter) / im Menue: auswaehlen
//   M5 lang  = Menue oeffnen / im Menue + Wuerfeln: zurueck zum Gesicht
//   B kurz   = im Menue: runter
//   Menue: Wuerfeln, Desktop-Modus AN/AUS, Ton AN/AUS, Zurueck
// NEU 10.2: WUERFELN - zwei Wuerfel, schuetteln oder M5 druecken
// NEU 10.1: Desktop-Modus AN/AUS (seit 10.2 im Menue)
//   AN  = BRO folgt dem PC (wie bisher)
//   AUS = SOLO: Augen immer offen, spielen/schuetteln auch ohne PC
//   Die Einstellung bleibt auch nach Neustart des Sticks erhalten.
// NEU 10.0: M5-Taste blaettert Gesicht -> Uhr -> Wetter -> Gesicht
//           Taste B kurz ist frei, lang = Ton an/aus
// NEU 10.0: Antippen weniger empfindlich (nur aus der Ruhe, kein Tragen)
// NEU 9.9: Schuetteln -> schwindelig, Antippen -> ueberrascht/aufwachen
// NEU 9.9: Roboter-Geraeusche (Taste B lang druecken = Ton an/aus,
//          22-7 Uhr automatisch leise)
// NEU 9.9: Wetterseite (Open-Meteo, ohne Anmeldung)
// NEU 9.9: ANGRY -> rote Augen + rote LED pulsiert
// 9.8: Akkustand im Uhr-Modus
// 9.7: /shutdown -> sofort OFFLINE beim Herunterfahren
// 9.6: ONLINE/OFFLINE, Uhr ueber M5-Taste, Lebenszeichen vom PC
// NEU 13.1: Fragezeichen beim Suchen auch hochkant gut sichtbar
// =================================

const char* FW_VERSION = "13.1";

// NEU 13.0: WLAN, Passwort und Stadt werden am Handy eingegeben und nur auf BRO gespeichert
const char* SETUP_AP = "BRO-AI-Setup";   // eigenes WLAN zum Einrichten
char hostName[20] = "bro-ai";            // beim Start z. B. bro-ai-3f2a (aus der Geraete-Nummer)
String wifiSsid, wifiPass;
char CITY[48] = "";                      // Stadt fuer das Wetter

// NEU 13.0: Einrichtung, Kopplung, Update
bool setupMode = false, mdnsStarted = false, askDrawn = false;
String scanOptions;
String pairedToken, pairedName;
bool pairPending = false;
String pairName, pairNonce, pairResultNonce, pairResultToken;
int pairResultState = 0;
uint32_t pairUntil = 0;
bool updAskPending = false;
String updNonce, updResultNonce, updKey, updError;
int updResultState = 0;
uint32_t updAskUntil = 0, updKeyUntil = 0, restartAt = 0;
bool updAllowed = false, updOk = false;
size_t updTotal = 0, updDone = 0;
int updLastPct = -1;
int confirmItem = -1;                    // Menue: "Nochmal druecken" fuer Entkoppeln / WLAN neu
uint32_t confirmUntil = 0;

// Zeitzone Deutschland inkl. automatischer Sommer-/Winterzeit
const char* TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";

// Nach so vielen Millisekunden ohne Befehl vom PC gilt BRO AI als OFFLINE
const uint32_t PC_TIMEOUT = 90000;

// NEU 9.9: Rote LED (beim StickC Plus2 an GPIO 19)
const int LED_PIN = 19;
const bool LED_ACTIVE_HIGH = true;  // falls die LED genau falsch herum leuchtet: false

// NEU 9.9: Bewegungssensor-Empfindlichkeit (in g Abweichung von der Ruhe)
const float SHAKE_LEVEL = 1.2;      // kraeftiger Ausschlag
const float TAP_LEVEL = 1.0;        // Antippen (10.0: vorher 0.6)
const float MOTION_LEVEL = 0.15;    // ab hier gilt der Stick als "bewegt"
const uint32_t REST_BEFORE_TAP = 700;  // so lange muss er vorher ruhig liegen (ms)
const int SHAKES_FOR_DIZZY = 4;     // so viele Ausschlaege = schwindelig

// NEU 10.3: Wuerfeln per Schuetteln (weniger empfindlich als in 10.2)
const float DICE_SHAKE_LEVEL = 1.6;   // kraeftiger Ausschlag (10.2: 1.2, einmal reichte)
const int DICE_SHAKES = 3;            // so viele Ausschlaege ...
const uint32_t DICE_SHAKE_WINDOW = 700; // ... innerhalb dieser Zeit (ms)

// NEU 10.6: Loecher-Brett - wie stark die Kugel auf Kippen reagiert
const float BOARD_TILT_SPEED = 0.35;   // hoeher = Kugel rollt schneller

// NEU 10.7: Mikrofon (Werte 0-32767)
const int CLAP_LEVEL = 9000;           // so laut muss ein Klatscher sein (hoeher = unempfindlicher)
const int LOUD_LEVEL = 2500;           // Durchschnitt ab hier = "laut"
const uint32_t LOUD_TIME = 1500;       // so lange laut, bis er die Augen zukneift (ms)

// NEU 11.3: Kitzeln, Kopfstand, Schlaefrigkeit, Musik
const float TICKLE_LEVEL = 0.35;       // sanfter Ausschlag (unter TAP_LEVEL)
const int TICKLE_SHAKES = 4;           // so viele Ausschlaege in 1,2 s = kichern (wenn sanft)
const float DIZZY_LEVEL = 2.2;         // ab dieser Staerke (g) = schwindelig statt kichern
const float GIGGLE_MIN = 0.6;          // darunter = nur Tragen/Wackeln, keine Reaktion
const float UPSIDE_LEVEL = -0.6;       // Stick steht Kopf (Schwerkraft zeigt nach "oben")
const uint32_t STILL_DROWSY = 4UL * 60 * 1000;  // so lange alles still -> Augen werden schwer
const uint32_t STILL_SLEEP  = 6UL * 60 * 1000;  // ... und dann schlaeft er ein (nur SOLO)
const int MUSIC_LEVEL = 600;           // Mikro-Durchschnitt ab hier zaehlt als Musik/Geraeusch
const int MUSIC_BEATS_MIN = 5;         // so viele Takte in 4 s = Musik

// NEU 10.7: Langeweile
const uint32_t BORED_AFTER = 60000;    // so lange ohne Beschaeftigung -> eigene Aktionen (ms)
const uint32_t LIFE_ACT_MIN = 60000;   // Abstand zwischen Aktionen (ms) ...
const uint32_t LIFE_ACT_MAX = 150000;  // ... zufaellig dazwischen

WebServer server(80);
DNSServer dns;
M5Canvas canvasL(&M5.Display);   // quer (240 x 135)
M5Canvas canvasP(&M5.Display);   // NEU 11.5: hochkant (135 x 240)
M5Canvas* cv = &canvasL;         // NEU 11.5: hierauf wird gerade gezeichnet
#define canvas (*cv)

// NEU 11.5: Ausrichtung
const float PORTRAIT_FACE_Y = 128;   // Hoehe des Gesichts hochkant (Mitte)
const int PORTRAIT_BUBBLE_BOTTOM = 86;   // Spitze der Sprechblase hochkant (groesser = weiter unten)
const int PORTRAIT_ROT = 0;      // Hochkant mit USB-C unten. Steht das Bild auf dem Kopf: 2 eintragen
bool portraitWanted = false;     // Einstellung (gespeichert)
bool portraitOk = false;         // Speicher fuer das Hochkant-Bild vorhanden
int curRot = 1;                  // aktuelle Display-Drehung (1 = quer)
bool faceToPortrait = false;     // Gesicht wird gerade fuer hochkant gezeichnet
const char* portraitBubble = nullptr;
bool portraitQuestion = false;   // NEU 13.1: Fragezeichen hochkant

enum BuddyState {
  ACTIVE,
  TYPING,
  LOOK,
  IDLE,
  ANGRY
};

// NEU 9.9: Anzeigeseiten
enum Screen {
  SCREEN_FACE,
  SCREEN_CLOCK,
  SCREEN_WEATHER,
  SCREEN_MENU,    // NEU 10.2
  SCREEN_DICE,    // NEU 10.2
  SCREEN_MAZE,    // NEU 10.4 (ab 10.6 Loecher-Brett)
  SCREEN_COIN,    // NEU 10.6
  SCREEN_SLOT,    // NEU 11.0: Automat
  SCREEN_METEOR,  // NEU 11.7: Meteoritenregen
  SCREEN_POTATO,  // NEU 11.7: Heisse Kartoffel
  SCREEN_FISH,    // NEU 11.8: Angeln
  SCREEN_LEVEL,   // NEU 12.0: Wasserwaage
  SCREEN_BRUSH,   // NEU 12.0: Zaehneputzen
  SCREEN_NETINFO  // NEU 13.0: Verbindung
};

// NEU 9.9: kurze Reaktionen, die das Gesicht fuer ein paar Sekunden ueberlagern
enum Reaction {
  REACT_NONE,
  REACT_DIZZY,
  REACT_SURPRISED,
  REACT_HAPPY,    // NEU 10.7: ^ ^ Augen
  REACT_LOUD,     // NEU 10.7: > < Augen
  REACT_YAWN,     // NEU 10.8: gaehnen
  REACT_STRETCH,  // NEU 10.8: strecken + Augen reiben
  REACT_GIGGLE,   // NEU 11.3: kichern (gekitzelt)
  REACT_UPSIDE    // NEU 11.3: steht Kopf -> beschwert sich
};

// NEU 10.7: eigene Aktionen, wenn ihm langweilig ist
enum LifeAct {
  ACT_NONE,
  ACT_WHISTLE,
  ACT_LOOKAROUND,
  ACT_DOZE,
  ACT_ASKPLAY,
  ACT_POUT
};

enum WeatherIcon { W_SUN, W_PARTLY, W_CLOUD, W_FOG, W_RAIN, W_SNOW, W_THUNDER };

BuddyState state = ACTIVE;
Screen screen = SCREEN_FACE;
Reaction reaction = REACT_NONE;
uint32_t reactionUntil = 0;

int lookX = 0;
int lookY = 0;

bool blinking = false;
uint32_t blinkStart = 0;
uint32_t nextBlink = 0;
uint32_t nextLook = 0;
uint32_t angryUntil = 0;

// PC-Verbindung und Uhr
uint32_t lastPcContact = 0;
bool pcSeen = false;
bool shownOnline = false;
time_t lastClockSecond = 0;

// Akkustand
int batteryLevel = -1;
uint32_t nextBatteryCheck = 0;

// NEU 10.1: Desktop-Modus
Preferences prefs;
bool desktopMode = true;     // true = folgt dem PC, false = SOLO
bool wifiSolo = false;       // NEU 11.1: kein WLAN gefunden -> vorlaeufig SOLO
uint32_t nextWifiTry = 0;    // NEU 11.1
const uint32_t WIFI_START_WAIT = 10000;   // NEU 11.1: so lange beim Start suchen (ms)
BuddyState pcState = ACTIVE; // was der PC zuletzt wollte

// NEU 9.9: Ton
bool soundOn = true;
bool quietWanted = true;    // NEU 11.2: Nachtruhe 22-7 Uhr (im Menue abschaltbar)
bool booting = true;

// NEU 9.9: Hinweis unten im Bild (z. B. "Ton AUS")
char toastText[24] = "";
uint32_t toastUntil = 0;

// NEU 9.9: Bewegungssensor
uint32_t imuIgnoreUntil = 0;
uint32_t motionWindowStart = 0;
int motionSpikes = 0;
float maxDeviation = 0;
uint32_t lastSpike = 0;
uint32_t lastMotion = 0;     // NEU 10.0: letzte Bewegung
bool windowFromRest = false; // NEU 10.0: Stoss kam aus der Ruhe
uint32_t lastWindowMotion = 0;
uint32_t nextDizzyFrame = 0;
int dizzyPhase = 0;

// NEU 9.9: Wetter
bool weatherOk = false;
bool weatherLocOk = false;
float weatherLat = 0;
float weatherLon = 0;
float weatherTemp = 0;
int weatherCode = -1;
float todayMin = 0, todayMax = 0, tomorrowMin = 0, tomorrowMax = 0;
int tomorrowCode = -1;
uint32_t nextWeatherUpdate = 0;
char weatherError[24] = "Wetter laedt...";

// NEU 10.7: Laune und Langeweile
float mood = 60;                 // 0 = gelangweilt ... 100 = super Laune
uint32_t lastInteraction = 0;
uint32_t nextMoodTick = 0;
LifeAct act = ACT_NONE;
uint32_t actStart = 0, actUntil = 0;
uint32_t nextLifeAct = 0;
bool dozeSnapped = false;
uint32_t winkUntil = 0;
int winkEye = 0;
uint32_t crossUntil = 0;
bool doubleBlinkPending = false;
uint32_t nextAnimFrame = 0;

// NEU 11.3: Kitzeln, Kopfstand, Neigung, Schlaefrigkeit, Musik
int tickleCount = 0;
uint32_t tickleStart = 0;
bool tickleAbove = false;
uint32_t upsideSince = 0;
bool upsideDown = false;
uint32_t nextUpsideSay = 0;
float tiltBaseX = 0, tiltBaseY = 1;
uint32_t lastTiltCalc = 0;
bool tiltActive = false;
uint32_t lastNoiseAt = 0;
bool soloSleep = false;
float musicSlow = 0;
uint32_t lastBeatAt = 0;
int beatCount = 0;
int musicFrames = 0, musicLoudFrames = 0;
uint32_t musicWindowStart = 0;
uint32_t musicUntil = 0;
int beatSide = 1;

// NEU 10.8: Sprechblase
char sayText[32] = "";
uint32_t sayStart = 0, sayUntil = 0;
uint32_t reactionStart = 0;
uint32_t nextAngrySay = 0;

// NEU 10.7: Mikrofon
bool micWanted = true;           // Menue: Mikro AN/AUS
bool micOn = false;              // gerade Mikro statt Lautsprecher aktiv
bool micStarted = false;
int micWarmup = 0;
int16_t micBuf[256];
float micFloor = 300;
uint32_t lastSoundEnd = 0;
int clapCount = 0;
uint32_t firstClapAt = 0, lastClapAt = 0;
uint32_t loudSince = 0;

// NEU 10.2: Menue
// NEU 11.2: Hauptmenue + Untermenue Einstellungen
// Eintraege (Nummern fuer menuLabel/menuSelect):
//  0 Wuerfeln, 1 Muenzwurf, 2 Automat, 3 Labyrinth, 4 Desktop, 5 Ton, 6 Mikro,
//  7 Zurueck (zum Gesicht), 8 Einstellungen, 9 Nachtruhe, 10 Zurueck (zum Hauptmenue)
//  11 Ausrichtung, 12 Meteoritenregen, 13 Heisse Kartoffel, 14 Angeln
//  12.0: 15 Spiele, 16 Helfer, 17 Zurueck (aus Spiele), 18 Wasserwaage, 19 Zaehneputzen,
//        20 Trink-Erinnerung, 21 Zurueck (aus Helfer)
//  13.0: 22 Verbindung, 23 Entkoppeln, 24 WLAN neu
const int MENU_MAIN[] = {15, 16, 8, 7};                     // 12.0: Spiele, Helfer, Einstellungen, Zurueck
const int MENU_GAMES[] = {0, 1, 2, 3, 12, 13, 14, 17};      // 12.0: alle Spiele im Untermenue
const int MENU_HELP[] = {18, 19, 20, 21};                   // 12.0: Helfer
const int MENU_SETTINGS[] = {4, 5, 6, 9, 11, 22, 23, 24, 10};   // 11.5: + Ausrichtung, 13.0: + Verbindung, Entkoppeln, WLAN neu
const int MENU_MAIN_COUNT = sizeof(MENU_MAIN) / sizeof(int);
const int MENU_GAMES_COUNT = sizeof(MENU_GAMES) / sizeof(int);
const int MENU_HELP_COUNT = sizeof(MENU_HELP) / sizeof(int);
const int MENU_SETTINGS_COUNT = sizeof(MENU_SETTINGS) / sizeof(int);
int menuLevel = 0;                 // 0 = Hauptmenue, 1 = Einstellungen, 2 = Spiele, 3 = Helfer
bool drinkWanted = false;          // NEU 12.0: Trink-Erinnerung an/aus
bool drinkAsking = false;          // NEU 12.0: BRO fragt gerade "Schluck Wasser?"
int menuIndex = 0;

int menuCount() {
  if (menuLevel == 1) return MENU_SETTINGS_COUNT;
  if (menuLevel == 2) return MENU_GAMES_COUNT;
  if (menuLevel == 3) return MENU_HELP_COUNT;
  return MENU_MAIN_COUNT;
}

int menuItem(int pos) {
  if (menuLevel == 1) return MENU_SETTINGS[pos];
  if (menuLevel == 2) return MENU_GAMES[pos];
  if (menuLevel == 3) return MENU_HELP[pos];
  return MENU_MAIN[pos];
}

// 12.0: aus einem Untermenue zurueck ins Hauptmenue (Auswahl bleibt auf dem Untermenue)
void menuBackToMain() {
  menuIndex = (menuLevel == 2) ? 0 : (menuLevel == 3) ? 1 : 2;
  menuLevel = 0;
}

// NEU 10.2: Wuerfel
int dice1 = 1, dice2 = 1;
bool diceRolled = false;
bool diceRolling = false;
uint32_t diceRollEnd = 0;
uint32_t nextDiceFrame = 0;
uint32_t diceShakeStart = 0;   // NEU 10.3
int diceShakeCount = 0;        // NEU 10.3
uint32_t lastDiceSpike = 0;    // NEU 10.3
uint32_t slotLedUntil = 0;     // NEU 11.0: LED blinkt bei Gewinn

const char* WEEKDAYS[] = {
  "Sonntag", "Montag", "Dienstag", "Mittwoch",
  "Donnerstag", "Freitag", "Samstag"
};


// =================================
// NEU 9.9: GERAEUSCHE
// =================================

Note soundQueue[12];
int soundLength = 0;
int soundPos = 0;
uint32_t nextNoteAt = 0;

const Note SND_START[]     = {{880, 80}, {1320, 80}, {1760, 140}};
const Note SND_WAKE[]      = {{660, 60}, {990, 100}};
const Note SND_SLEEP[]     = {{990, 90}, {660, 90}, {440, 160}};
const Note SND_ANGRY[]     = {{220, 160}, {0, 60}, {196, 300}};
const Note SND_DIZZY[]     = {{600, 60}, {480, 60}, {720, 60}, {420, 60}, {660, 60}, {360, 140}};
const Note SND_SURPRISED[] = {{700, 50}, {1400, 130}};
const Note SND_CLICK[]     = {{1500, 25}};
const Note SND_SOUND_ON[]  = {{800, 60}, {1200, 90}};
const Note SND_MENU[]      = {{900, 40}, {1300, 60}};
const Note SND_TICK[]      = {{2000, 8}};
const Note SND_DICE_DONE[] = {{1000, 60}, {1500, 90}};
const Note SND_PASCH[]     = {{1000, 70}, {1300, 70}, {1600, 70}, {2000, 160}};
const Note SND_HAPPY[]     = {{1200, 60}, {1500, 60}, {1800, 60}, {2400, 140}};   // NEU 10.7
const Note SND_WHISTLE1[]  = {{1568, 180}, {1319, 180}, {1568, 180}, {2093, 320}};
const Note SND_WHISTLE2[]  = {{1047, 150}, {1319, 150}, {1568, 150}, {1319, 150}, {1047, 300}};
const Note SND_ASK[]       = {{900, 70}, {1400, 130}};
const Note SND_POUT[]      = {{700, 120}, {500, 240}};
const Note SND_YAWN[]      = {{520, 220}, {470, 260}, {420, 320}, {360, 420}};  // NEU 10.8
const Note SND_STRETCH[]   = {{400, 150}, {550, 150}, {750, 150}, {1000, 260}};
const Note SND_GIGGLE[]    = {{1800, 50}, {0, 40}, {2100, 50}, {0, 40}, {1800, 50}, {0, 40}, {2300, 50}, {0, 40}, {2000, 90}};  // NEU 11.3
const Note SND_COMPLAIN[]  = {{500, 120}, {420, 120}, {500, 120}, {350, 260}};                                            // NEU 11.3

bool isQuietTime() {

  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < (2024 - 1900)) {
    return false;  // Uhrzeit unbekannt -> nicht leise
  }
  return t.tm_hour >= 22 || t.tm_hour < 7;
}

void playSound(const Note* notes, int count, bool force) {

  if (!force && (!soundOn || (quietWanted && isQuietTime()))) {   // 11.2: Nachtruhe abschaltbar
    return;
  }
  if (count > 12) count = 12;

  for (int i = 0; i < count; i++) {
    soundQueue[i] = notes[i];
  }
  soundLength = count;
  soundPos = 0;
  nextNoteAt = millis();
}

#define PLAY(snd) playSound(snd, sizeof(snd) / sizeof(Note), false)

void updateSound() {

  if (micOn) {
    return;  // NEU 10.7: erst Lautsprecher einschalten (macht updateAudio)
  }

  if (soundPos >= soundLength || millis() < nextNoteAt) {
    return;
  }

  Note n = soundQueue[soundPos++];
  if (n.freq > 0) {
    M5.Speaker.tone(n.freq, n.ms);
  }
  nextNoteAt = millis() + n.ms + 10;
}


// =================================
// NEU 9.9: ROTE LED
// =================================

void setLed(int brightness) {

  if (!LED_ACTIVE_HIGH) {
    brightness = 255 - brightness;
  }
  analogWrite(LED_PIN, brightness);
}

void updateLed() {

  if (millis() < slotLedUntil) {
    // NEU 11.0: Automat-Gewinn -> schnelles Blinken
    setLed((millis() / 120) % 2 ? 255 : 0);
  } else if (state == ANGRY) {
    // langsames Pulsieren
    float wave = (sinf(millis() / 250.0f) + 1.0f) / 2.0f;
    setLed(30 + (int)(wave * 225));
  } else {
    setLed(0);
  }
}


// =================================
// PC-VERBINDUNG
// =================================

bool isPcOnline() {

  return pcSeen &&
         WiFi.status() == WL_CONNECTED &&
         millis() - lastPcContact < PC_TIMEOUT;
}

void pcContact() {

  lastPcContact = millis();
  pcSeen = true;
}


// =================================
// NEU 11.5: AUSRICHTUNG (QUER / HOCHKANT)
// =================================

// Hochkant nur fuer Gesicht, Uhr und Wetter
void applyRotation() {

  bool p = portraitWanted && portraitOk &&
           (screen == SCREEN_FACE || screen == SCREEN_CLOCK || screen == SCREEN_WEATHER);
  int want = p ? PORTRAIT_ROT : 1;
  if (want != curRot) {
    curRot = want;
    M5.Display.setRotation(want);
    M5.Display.fillScreen(TFT_BLACK);
  }
}

bool portraitNow() {
  return curRot != 1;
}

// Neigung umrechnen: x = nach rechts, y = nach unten (wie das Bild gerade steht)
void screenTilt(float ax, float ay, float& sx, float& sy) {

  if (portraitNow()) {
    sx = -ax;    // hochkant: USB-C zeigt nach unten
    sy = ay;
  } else {
    sx = ay;
    sy = ax;
  }
}

// =================================
// KOPFZEILE
// =================================

void drawBattery() {

  if (batteryLevel < 0) {
    return;
  }

  uint16_t color = TFT_GREEN;
  if (batteryLevel <= 50) color = TFT_YELLOW;
  if (batteryLevel <= 20) color = TFT_RED;

  char text[6];
  snprintf(text, sizeof(text), "%d%%", batteryLevel);

  int textX = canvas.width() - 5 - canvas.textWidth(text);

  int iconW = 16;
  int iconH = 8;
  int iconX = textX - 4 - iconW - 2;
  int iconY = 5;

  canvas.drawRect(iconX, iconY, iconW, iconH, color);
  canvas.fillRect(iconX + iconW, iconY + 2, 2, iconH - 4, color);

  int fillW = (iconW - 4) * batteryLevel / 100;
  if (fillW > 0) {
    canvas.fillRect(iconX + 2, iconY + 2, fillW, iconH - 4, color);
  }

  canvas.setTextColor(color);
  canvas.drawString(text, textX, 5);
}

// BRO AI links; rechts ONLINE/OFFLINE (Gesicht) oder Akku (Uhr/Wetter)
void drawHeader() {

  if (faceToPortrait) return;   // 11.5: kommt spaeter ins Hochkant-Bild

  canvas.setTextSize(1);

  canvas.setTextColor(TFT_CYAN);
  canvas.drawString("BRO AI", 5, 5);

  if (screen == SCREEN_MENU || screen == SCREEN_DICE || screen == SCREEN_MAZE || screen == SCREEN_COIN ||
      screen == SCREEN_SLOT || screen == SCREEN_METEOR || screen == SCREEN_POTATO || screen == SCREEN_FISH ||
      screen == SCREEN_LEVEL || screen == SCREEN_BRUSH || screen == SCREEN_NETINFO) {

    // NEU 10.2: Titel in der Mitte, Akku rechts
    const char* title = (screen == SCREEN_MENU) ? (menuLevel == 1 ? "EINSTELLUNGEN" : menuLevel == 2 ? "SPIELE" :
                                                   menuLevel == 3 ? "HELFER" : "MENUE") : (screen == SCREEN_DICE) ? "WUERFELN" :
                        (screen == SCREEN_COIN) ? "MUENZE" : (screen == SCREEN_SLOT) ? "AUTOMAT" :
                        (screen == SCREEN_METEOR) ? "METEORITEN" : (screen == SCREEN_POTATO) ? "KARTOFFEL" :
                        (screen == SCREEN_FISH) ? "ANGELN" : (screen == SCREEN_LEVEL) ? "WASSERWAAGE" :
                        (screen == SCREEN_BRUSH) ? "ZAEHNEPUTZEN" : (screen == SCREEN_NETINFO) ? "VERBINDUNG" : "";
    canvas.setTextColor(TFT_WHITE);
    canvas.drawString(title, (240 - canvas.textWidth(title)) / 2, 5);
    drawBattery();

  } else if (screen != SCREEN_FACE) {

    drawBattery();

  } else if (!desktopMode) {

    // NEU 10.1: SOLO-Modus anzeigen
    canvas.setTextColor(TFT_YELLOW);
    canvas.drawString("SOLO", canvas.width() - 5 - canvas.textWidth("SOLO"), 5);

  } else {

    const char* status = isPcOnline() ? "ONLINE" : "OFFLINE";
    uint16_t color = isPcOnline() ? TFT_GREEN : TFT_RED;

    canvas.setTextColor(color);
    canvas.drawString(status, canvas.width() - 5 - canvas.textWidth(status), 5);
  }

  canvas.setTextColor(TFT_CYAN);
}

// NEU 9.9: Hinweis unten
void drawToast() {

  if (millis() >= toastUntil || faceToPortrait) {
    return;
  }

  canvas.setTextSize(1);
  int w = canvas.textWidth(toastText) + 12;
  int x = (canvas.width() - w) / 2;
  int y = canvas.height() - 17;   // 11.5: passt quer und hochkant

  canvas.fillRoundRect(x, y, w, 14, 4, TFT_DARKGREY);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(toastText, x + 6, y + 3);
  canvas.setTextColor(TFT_CYAN);
}

void showToast(const char* text) {

  strncpy(toastText, text, sizeof(toastText) - 1);
  toastText[sizeof(toastText) - 1] = 0;
  toastUntil = millis() + 1500;
}

// NEU 10.8: Sprechblase nach delayMs fuer durationMs anzeigen
void sayLater(const char* text, uint32_t delayMs, uint32_t durationMs) {

  strncpy(sayText, text, sizeof(sayText) - 1);
  sayText[sizeof(sayText) - 1] = 0;
  sayStart = millis() + delayMs;
  sayUntil = sayStart + durationMs + 3000;   // 10.9: jede Sprechblase 3 s laenger
}

void say(const char* text, uint32_t durationMs) {
  sayLater(text, 0, durationMs);
}

// Begruessung je nach Tageszeit
const char* greetingText() {

  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < (2024 - 1900)) return "Hallo!";
  if (t.tm_hour >= 5 && t.tm_hour < 11) return "Guten Morgen!";
  if (t.tm_hour >= 11 && t.tm_hour < 14) return "Mahlzeit!";
  if (t.tm_hour >= 14 && t.tm_hour < 18) return "Hallo! :)";
  if (t.tm_hour >= 18 && t.tm_hour < 22) return "Guten Abend!";
  return "Noch so spaet wach?";
}


// =================================
// UHR
// =================================

void drawClock() {

  applyRotation();                 // NEU 11.5
  if (portraitNow()) {
    drawClockPortrait();
    return;
  }

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  struct tm t;
  bool timeOk = getLocalTime(&t, 0) && t.tm_year >= (2024 - 1900);

  canvas.setTextColor(TFT_CYAN);

  if (!timeOk) {

    canvas.setTextSize(2);
    const char* msg = wifiSolo ? "Kein WLAN" : "Uhrzeit laedt...";   // 11.1
    canvas.drawString(msg, (240 - canvas.textWidth(msg)) / 2, 60);

  } else {

    char buf[20];

    strftime(buf, sizeof(buf), "%H:%M:%S", &t);   // 11.6: quer mit Sekunden
    canvas.setTextSize(4);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 36);

    canvas.setTextSize(2);
    const char* day = WEEKDAYS[t.tm_wday];
    canvas.drawString(day, (240 - canvas.textWidth(day)) / 2, 84);

    strftime(buf, sizeof(buf), "%d.%m.%Y", &t);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 108);
  }

  drawToast();
  canvas.pushSprite(0, 0);
}


// NEU 11.5: Uhr hochkant
void drawClockPortrait() {

  cv = &canvasP;
  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  struct tm t;
  bool timeOk = getLocalTime(&t, 0) && t.tm_year >= (2024 - 1900);
  canvas.setTextColor(TFT_CYAN);

  if (!timeOk) {

    canvas.setTextSize(2);
    const char* l1 = wifiSolo ? "Kein" : "Uhrzeit";
    const char* l2 = wifiSolo ? "WLAN" : "laedt...";
    canvas.drawString(l1, (135 - canvas.textWidth(l1)) / 2, 100);
    canvas.drawString(l2, (135 - canvas.textWidth(l2)) / 2, 122);

  } else {

    char buf[20];
    canvas.setTextColor(TFT_WHITE);
    strftime(buf, sizeof(buf), "%H:%M", &t);   // 11.6: hochkant ohne Sekunden
    canvas.setTextSize(4);
    canvas.drawString(buf, (135 - canvas.textWidth(buf)) / 2, 78);

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_CYAN);
    const char* day = WEEKDAYS[t.tm_wday];
    canvas.drawString(day, (135 - canvas.textWidth(day)) / 2, 132);

    strftime(buf, sizeof(buf), "%d.%m.%Y", &t);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.drawString(buf, (135 - canvas.textWidth(buf)) / 2, 157);
    canvas.setTextColor(TFT_CYAN);
  }

  drawToast();
  canvas.pushSprite(0, 0);
  cv = &canvasL;
}

// =================================
// NEU 9.9: WETTER
// =================================

WeatherIcon iconForCode(int code) {

  if (code == 0) return W_SUN;
  if (code == 1 || code == 2) return W_PARTLY;
  if (code == 3) return W_CLOUD;
  if (code == 45 || code == 48) return W_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return W_SNOW;
  if (code >= 95) return W_THUNDER;
  return W_RAIN;  // Niesel, Regen, Schauer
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

  canvas.fillCircle(cx - 9 * s, cy + 3 * s, 8 * s, color);
  canvas.fillCircle(cx + 1 * s, cy - 3 * s, 11 * s, color);
  canvas.fillCircle(cx + 11 * s, cy + 3 * s, 8 * s, color);
  canvas.fillRect(cx - 9 * s, cy + 3 * s, 20 * s, 8 * s, color);
}

void drawSun(int cx, int cy, float s) {

  canvas.fillCircle(cx, cy, 9 * s, TFT_YELLOW);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    canvas.drawLine(cx + cosf(a) * 12 * s, cy + sinf(a) * 12 * s,
                    cx + cosf(a) * 17 * s, cy + sinf(a) * 17 * s, TFT_YELLOW);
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
        canvas.fillRoundRect(cx - 16 * s, cy - 10 * s + i * 7 * s, 32 * s, 3 * s + 1, 1, TFT_LIGHTGREY);
      }
      break;

    case W_RAIN:
      drawCloud(cx, cy - 5 * s, s, TFT_LIGHTGREY);
      for (int i = -1; i <= 1; i++) {
        canvas.drawLine(cx + i * 8 * s, cy + 9 * s, cx + i * 8 * s - 3 * s, cy + 17 * s, TFT_BLUE);
        canvas.drawLine(cx + i * 8 * s + 1, cy + 9 * s, cx + i * 8 * s - 3 * s + 1, cy + 17 * s, TFT_BLUE);
      }
      break;

    case W_SNOW:
      drawCloud(cx, cy - 5 * s, s, TFT_LIGHTGREY);
      for (int i = -1; i <= 1; i++) {
        canvas.fillCircle(cx + i * 8 * s, cy + 12 * s + (i == 0 ? 4 * s : 0), 2 * s + 1, TFT_WHITE);
      }
      break;

    case W_THUNDER:
      drawCloud(cx, cy - 5 * s, s, TFT_DARKGREY);
      canvas.fillTriangle(cx + 2 * s, cy + 6 * s, cx - 6 * s, cy + 14 * s, cx, cy + 14 * s, TFT_YELLOW);
      canvas.fillTriangle(cx, cy + 12 * s, cx + 6 * s, cy + 12 * s, cx - 3 * s, cy + 22 * s, TFT_YELLOW);
      break;
  }
}

// Temperatur mit Grad-Zeichen (gezeichneter Kreis, die Schrift hat kein Grad)
void drawTemp(float value, int x, int y, int size) {

  char buf[8];
  snprintf(buf, sizeof(buf), "%d", (int)lroundf(value));
  canvas.setTextSize(size);
  canvas.drawString(buf, x, y);
  int w = canvas.textWidth(buf);
  canvas.drawCircle(x + w + size + 1, y + size + 1, size, canvas.getTextStyle().fore_rgb888);
}

void drawWeather() {

  applyRotation();                 // NEU 11.5
  if (portraitNow()) {
    drawWeatherPortrait();
    return;
  }

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  // Stadt in der Mitte der Kopfzeile
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(cityShow(), (240 - canvas.textWidth(cityShow())) / 2, 5);
  canvas.setTextColor(TFT_CYAN);

  if (!weatherOk) {

    canvas.setTextSize(2);
    canvas.drawString(weatherError, (240 - canvas.textWidth(weatherError)) / 2, 60);

  } else {

    // Jetzt: Symbol links, Temperatur + Text rechts
    drawWeatherIcon(weatherCode, 48, 50, 1.3f);

    canvas.setTextColor(TFT_WHITE);
    drawTemp(weatherTemp, 100, 26, 4);
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    canvas.drawString(textForCode(weatherCode), 100, 66);

    // Trennlinie
    canvas.drawFastHLine(8, 90, 224, TFT_DARKGREY);

    // Heute
    canvas.setTextSize(1);
    canvas.drawString("Heute", 10, 97);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d/%d", (int)lroundf(todayMin), (int)lroundf(todayMax));
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(2);
    canvas.drawString(buf, 10, 110);

    // Morgen
    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(1);
    canvas.drawString("Morgen", 125, 97);
    snprintf(buf, sizeof(buf), "%d/%d", (int)lroundf(tomorrowMin), (int)lroundf(tomorrowMax));
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(2);
    canvas.drawString(buf, 125, 110);
    drawWeatherIcon(tomorrowCode, 218, 113, 0.55f);
    canvas.setTextColor(TFT_CYAN);
  }

  drawToast();
  canvas.pushSprite(0, 0);
}

// NEU 11.5: Wetter hochkant
void drawWeatherPortrait() {

  cv = &canvasP;
  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(cityShow(), (135 - canvas.textWidth(cityShow())) / 2, 20);
  canvas.setTextColor(TFT_CYAN);

  if (!weatherOk) {

    canvas.setTextSize(1);
    canvas.drawString(weatherError, (135 - canvas.textWidth(weatherError)) / 2, 110);

  } else {

    drawWeatherIcon(weatherCode, 67, 62, 1.3f);

    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(4);
    char t[8];
    snprintf(t, sizeof(t), "%d", (int)lroundf(weatherTemp));
    drawTemp(weatherTemp, (135 - canvas.textWidth(t)) / 2 - 4, 98, 4);

    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(2);
    const char* txt = textForCode(weatherCode);
    canvas.drawString(txt, (135 - canvas.textWidth(txt)) / 2, 138);

    canvas.drawFastHLine(8, 162, 119, TFT_DARKGREY);

    char buf[16];
    canvas.setTextSize(1);
    canvas.drawString("Heute", 8, 170);
    snprintf(buf, sizeof(buf), "%d/%d", (int)lroundf(todayMin), (int)lroundf(todayMax));
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(2);
    canvas.drawString(buf, 8, 181);

    canvas.setTextColor(TFT_CYAN);
    canvas.setTextSize(1);
    canvas.drawString("Morgen", 8, 202);
    snprintf(buf, sizeof(buf), "%d/%d", (int)lroundf(tomorrowMin), (int)lroundf(tomorrowMax));
    canvas.setTextColor(TFT_WHITE);
    canvas.setTextSize(2);
    canvas.drawString(buf, 8, 213);
    drawWeatherIcon(tomorrowCode, 112, 216, 0.55f);
    canvas.setTextColor(TFT_CYAN);
  }

  drawToast();
  canvas.pushSprite(0, 0);
  cv = &canvasL;
}

// --- Wetterdaten holen (einfaches Auslesen ohne Zusatz-Bibliothek) ---

String httpGet(const String& url) {

  HTTPClient http;
  http.setTimeout(4000);
  if (!http.begin(url)) {
    return "";
  }
  int code = http.GET();
  String body = (code == 200) ? http.getString() : "";
  http.end();
  return body;
}

// Zahl nach "key": ab Position from
bool readNumber(const String& s, const char* key, int from, float& out) {

  String k = String("\"") + key + "\":";
  int i = s.indexOf(k, from);
  if (i < 0) return false;
  out = s.substring(i + k.length()).toFloat();
  return true;
}

// erste zwei Werte aus "key":[a,b,...]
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

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  // 1. Stadt -> Koordinaten (nur einmal)
  if (!weatherLocOk) {

    String geo = httpGet(String("http://geocoding-api.open-meteo.com/v1/search?count=1&language=de&format=json&name=")
                         + urlEncode(CITY));
    int r = geo.indexOf("\"results\"");
    if (r >= 0 &&
        readNumber(geo, "latitude", r, weatherLat) &&
        readNumber(geo, "longitude", r, weatherLon)) {
      weatherLocOk = true;
    } else {
      strcpy(weatherError, geo.length() ? "Stadt unbekannt" : "Kein Wetter");
      weatherOk = false;
      return;
    }
  }

  // 2. Wetter holen
  String url = String("http://api.open-meteo.com/v1/forecast?latitude=") + String(weatherLat, 3) +
               "&longitude=" + String(weatherLon, 3) +
               "&current=temperature_2m,weather_code" +
               "&daily=weather_code,temperature_2m_max,temperature_2m_min" +
               "&timezone=Europe%2FBerlin&forecast_days=2";

  String w = httpGet(url);

  int cur = w.indexOf("\"current\":{");
  int day = w.indexOf("\"daily\":{");
  float code = -1, tCode = -1, dummy = 0;

  if (cur >= 0 && day >= 0 &&
      readNumber(w, "temperature_2m", cur, weatherTemp) &&
      readNumber(w, "weather_code", cur, code) &&
      readArray2(w, "weather_code", day, dummy, tCode) &&
      readArray2(w, "temperature_2m_max", day, todayMax, tomorrowMax) &&
      readArray2(w, "temperature_2m_min", day, todayMin, tomorrowMin)) {

    weatherCode = (int)code;
    tomorrowCode = (int)tCode;
    weatherOk = true;

  } else if (!weatherOk) {
    strcpy(weatherError, "Kein Wetter");
  }
}


// =================================
// GESICHT
// =================================

void drawSleepEyes() {

  for (int eye = 0; eye < 2; eye++) {

    int startX = (eye == 0) ? 43 : 137;
    int width = 60;

    for (int i = 0; i < width; i++) {

      float position = (float)i / width;
      float curve = (position - 0.5f) * 2.0f;

      int y1 = 67 + (int)(10 * (1.0f - curve * curve));

      int x1 = startX + i;
      int x2 = x1 + 1;

      float nextPosition = (float)(i + 1) / width;
      float nextCurve = (nextPosition - 0.5f) * 2.0f;

      int y2 = 67 + (int)(10 * (1.0f - nextCurve * nextCurve));

      canvas.drawLine(x1, y1, x2, y2, TFT_CYAN);
      canvas.drawLine(x1, y1 + 1, x2, y2 + 1, TFT_CYAN);
    }
  }
}

// NEU 9.9: Spiralaugen (schwindelig)
void drawDizzyFace() {

  for (int eye = 0; eye < 2; eye++) {

    int cx = (eye == 0) ? 72 : 167;
    int cy = 67;
    float rot = dizzyPhase * 0.6f * (eye == 0 ? 1 : -1);

    float px = cx, py = cy;
    for (int i = 1; i <= 60; i++) {
      float a = i * 0.32f + rot;
      float r = i * 0.42f;
      float x = cx + cosf(a) * r;
      float y = cy + sinf(a) * r;
      canvas.drawLine(px, py, x, y, TFT_CYAN);
      canvas.drawLine(px + 1, py, x + 1, y, TFT_CYAN);
      px = x; py = y;
    }
  }

  // Wellenmund
  for (int x = 100; x < 140; x++) {
    int y = 112 + (int)(3 * sinf((x + dizzyPhase * 3) * 0.4f));
    canvas.fillRect(x, y, 1, 2, TFT_CYAN);
  }
}

// NEU 9.9: grosse runde Augen + O-Mund (ueberrascht)
void drawSurprisedFace() {

  canvas.fillCircle(72, 64, 30, TFT_CYAN);
  canvas.fillCircle(167, 64, 30, TFT_CYAN);
  canvas.fillCircle(72, 64, 10, TFT_BLACK);
  canvas.fillCircle(167, 64, 10, TFT_BLACK);
  canvas.fillCircle(76, 59, 4, TFT_WHITE);
  canvas.fillCircle(171, 59, 4, TFT_WHITE);

  canvas.drawCircle(120, 113, 7, TFT_CYAN);
  canvas.drawCircle(120, 113, 6, TFT_CYAN);
}

// =================================
// NEU 10.2: MENUE
// =================================

void menuLabel(int i, char* buf, int size) {

  if (i == 0) snprintf(buf, size, "Wuerfeln");
  if (i == 1) snprintf(buf, size, "Muenzwurf");   // 10.9: Muenze vor Labyrinth
  if (i == 2) snprintf(buf, size, "Automat");     // NEU 11.0
  if (i == 3) snprintf(buf, size, "Labyrinth");
  if (i == 4) snprintf(buf, size, "Desktop: %s", desktopMode ? "AN" : "AUS");
  if (i == 5) snprintf(buf, size, "Ton: %s", soundOn ? "AN" : "AUS");
  if (i == 6) snprintf(buf, size, "Mikro: %s", micWanted ? "AN" : "AUS");
  if (i == 7) snprintf(buf, size, "Zurueck");
  if (i == 8) snprintf(buf, size, "Einstellungen");                         // NEU 11.2
  if (i == 9) snprintf(buf, size, "Nachtruhe: %s", quietWanted ? "AN" : "AUS");
  if (i == 10) snprintf(buf, size, "Zurueck");
  if (i == 12) snprintf(buf, size, "Meteoritenregen");    // NEU 11.7
  if (i == 13) snprintf(buf, size, "Heisse Kartoffel");   // NEU 11.7
  if (i == 14) snprintf(buf, size, "Angeln");             // NEU 11.8
  if (i == 15) snprintf(buf, size, "Spiele");             // NEU 12.0
  if (i == 16) snprintf(buf, size, "Helfer");
  if (i == 17) snprintf(buf, size, "Zurueck");
  if (i == 18) snprintf(buf, size, "Wasserwaage");
  if (i == 19) snprintf(buf, size, "Zaehneputzen");
  if (i == 20) snprintf(buf, size, "Trinken: %s", drinkWanted ? "AN" : "AUS");
  if (i == 21) snprintf(buf, size, "Zurueck");
  if (i == 11) snprintf(buf, size, "Ausrichtung: %s", portraitWanted ? "HOCH" : "QUER");   // NEU 11.5
  bool conf = (i == confirmItem && millis() < confirmUntil);   // NEU 13.0
  if (i == 22) snprintf(buf, size, "Verbindung");
  if (i == 23) snprintf(buf, size, conf ? "Sicher? Nochmal" : pairedToken.length() ? "Entkoppeln" : "(nicht gekoppelt)");
  if (i == 24) snprintf(buf, size, conf ? "Sicher? Nochmal" : "WLAN neu");
}

void drawMenu() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  canvas.setTextSize(2);

  // NEU 10.7: 6 Zeilen sichtbar, Liste rollt mit
  int first = menuIndex > 5 ? menuIndex - 5 : 0;

  for (int i = first; i < menuCount() && i < first + 6; i++) {

    int y = 17 + (i - first) * 17;
    char buf[24];
    menuLabel(menuItem(i), buf, sizeof(buf));   // 11.2

    if (i == menuIndex) {
      canvas.fillRoundRect(6, y, 228, 17, 5, TFT_CYAN);
      canvas.setTextColor(TFT_BLACK);
      canvas.drawString(">", 12, y + 1);
    } else {
      canvas.setTextColor(TFT_CYAN);
    }
    canvas.drawString(buf, 30, y + 1);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY);
  const char* hint = "B: runter   M5: OK   M5 lang: zurueck";
  canvas.drawString(hint, (240 - canvas.textWidth(hint)) / 2, 124);
  canvas.setTextColor(TFT_CYAN);

  drawToast();
  canvas.pushSprite(0, 0);
}


// =================================
// NEU 10.2: WUERFELN
// =================================

void drawDie(int x, int y, int value) {

  const int size = 56;
  canvas.fillRoundRect(x, y, size, size, 10, TFT_WHITE);

  int c = size / 2;
  int o = 15;  // Abstand der Augen von der Mitte
  int r = 5;
  uint16_t pip = TFT_BLACK;

  auto dot = [&](int dx, int dy) {
    canvas.fillCircle(x + c + dx, y + c + dy, r, pip);
  };

  if (value % 2 == 1) dot(0, 0);                      // 1, 3, 5
  if (value >= 2) { dot(-o, -o); dot(o, o); }         // 2-6
  if (value >= 4) { dot(o, -o); dot(-o, o); }         // 4-6
  if (value == 6) { dot(-o, 0); dot(o, 0); }          // 6
}

void drawDice() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  // leicht wackeln, solange gewuerfelt wird
  int jx = diceRolling ? random(-3, 4) : 0;
  int jy = diceRolling ? random(-3, 4) : 0;

  drawDie(50 + jx, 24 + jy, dice1);
  drawDie(134 - jx, 24 - jy, dice2);

  canvas.setTextSize(2);

  if (diceRolling) {

    canvas.setTextColor(TFT_CYAN);
    const char* t = "...";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 96);

  } else if (diceRolled) {

    char buf[24];
    if (dice1 == dice2) {
      snprintf(buf, sizeof(buf), "PASCH! %d", dice1 + dice2);
      canvas.setTextColor(TFT_YELLOW);
    } else {
      snprintf(buf, sizeof(buf), "Summe: %d", dice1 + dice2);
      canvas.setTextColor(TFT_WHITE);
    }
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 96);

  } else {

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_CYAN);
    const char* t = "Schuetteln oder M5 druecken";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 100);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY);
  const char* hint = "M5 lang: zurueck";
  canvas.drawString(hint, (240 - canvas.textWidth(hint)) / 2, 124);
  canvas.setTextColor(TFT_CYAN);

  drawToast();
  canvas.pushSprite(0, 0);
}

void startDiceRoll() {

  if (diceRolling) {
    return;
  }
  interact(3);  // NEU 10.7
  diceRolling = true;
  diceRollEnd = millis() + 900;
  nextDiceFrame = 0;
}

void updateDice() {

  if (!diceRolling) {
    return;
  }

  uint32_t now = millis();

  if (now >= diceRollEnd) {

    diceRolling = false;
    diceRolled = true;
    dice1 = random(1, 7);
    dice2 = random(1, 7);

    if (dice1 == dice2) {
      PLAY(SND_PASCH);
    } else {
      PLAY(SND_DICE_DONE);
    }
    imuIgnoreUntil = now + 800;
    drawDice();

  } else if (now >= nextDiceFrame) {

    nextDiceFrame = now + 80;
    dice1 = random(1, 7);
    dice2 = random(1, 7);
    PLAY(SND_TICK);
    drawDice();
  }
}

// =================================
// NEU 10.6: LOECHER-BRETT (Stick kippen, an Loechern vorbei ins Ziel)
// =================================

struct BoardLevel {
  int cellsX;     // Raster fuer den Weg (mehr = kurviger)
  int cellsY;
  int holes;      // so viele Loecher hoechstens
  int margin;     // Platz neben dem Weg (kleiner = enger)
};

const BoardLevel BOARD_LEVELS[] = {
  {3, 2, 22, 7},   // Level 1: leicht
  {4, 2, 34, 6},   // Level 2
  {5, 3, 48, 5},   // Level 3
  {6, 3, 62, 4},   // Level 4
  {7, 4, 80, 3}    // Level 5+: schwer (jedes Mal neues Brett)
};
const int BOARD_LEVEL_COUNT = 5;

const int BOARD_X0 = 2, BOARD_Y0 = 17, BOARD_X1 = 238, BOARD_Y1 = 133;  // Spielfeld
const float HOLE_R = 6.0f;
const float BALL_R = 4.0f;
const int MAX_HOLES = 90;
const int MAX_PATH = 40;

float holeX[MAX_HOLES], holeY[MAX_HOLES];
int holeCount = 0;
float pathX[MAX_PATH], pathY[MAX_PATH];  // Weg vom Start zum Ziel (Hilfslinie)
int pathCount = 0;
float startX = 0, startY = 0, goalX = 0, goalY = 0;

int boardLevel = 0;  // 0 = Level 1
float ballX = 0, ballY = 0, ballVX = 0, ballVY = 0;
bool boardWon = false;
bool boardTimerRunning = false;
uint32_t boardStartTime = 0;
uint32_t boardTime = 0;
int boardFalls = 0;
uint32_t fallUntil = 0;          // Kugel faellt gerade ins Loch
float fallX = 0, fallY = 0;
uint32_t boardBest[BOARD_LEVEL_COUNT] = {0, 0, 0, 0, 0};  // Rekorde (bis zum Ausschalten)
bool boardNewRecord = false;
uint32_t nextBoardFrame = 0;

const Note SND_FALL[] = {{800, 60}, {600, 60}, {400, 60}, {250, 160}};

int boardLevelIndex() {
  return boardLevel < BOARD_LEVEL_COUNT ? boardLevel : BOARD_LEVEL_COUNT - 1;
}

// Abstand Punkt -> Strecke
float distToSegment(float px, float py, float ax, float ay, float bx, float by) {

  float dx = bx - ax, dy = by - ay;
  float len2 = dx * dx + dy * dy;
  float t = len2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0;
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  float cx = ax + t * dx - px, cy = ay + t * dy - py;
  return sqrtf(cx * cx + cy * cy);
}

float distToPath(float px, float py) {

  float best = 9999;
  for (int i = 0; i + 1 < pathCount; i++) {
    float d = distToSegment(px, py, pathX[i], pathY[i], pathX[i + 1], pathY[i + 1]);
    if (d < best) best = d;
  }
  return best;
}

// Neues Brett: zufaelliger kurviger Weg, Loecher drumherum
void generateBoard() {

  const BoardLevel& L = BOARD_LEVELS[boardLevelIndex()];
  int cw = L.cellsX, ch = L.cellsY;
  float cellW = (float)(BOARD_X1 - BOARD_X0) / cw;
  float cellH = (float)(BOARD_Y1 - BOARD_Y0) / ch;

  // Weg: Tiefensuche durch ein Raster bis zum Ziel unten rechts.
  // 40 Versuche, der laengste (kurvigste) Weg gewinnt.
  static bool visited[4][7];
  static uint8_t stX[28], stY[28];
  static uint8_t bestX[28], bestY[28];
  int bestLen = 0;

  const int dx[4] = {1, -1, 0, 0};
  const int dy[4] = {0, 0, 1, -1};

  for (int attempt = 0; attempt < 40; attempt++) {

    for (int y = 0; y < 4; y++)
      for (int x = 0; x < 7; x++)
        visited[y][x] = false;

    int sp = 0;
    stX[sp] = 0; stY[sp] = 0; sp++;
    visited[0][0] = true;

    while (sp > 0) {

      int cx = stX[sp - 1], cy = stY[sp - 1];
      if (cx == cw - 1 && cy == ch - 1) break;   // Ziel erreicht: Stapel = Weg

      int options[4], n = 0;
      for (int d = 0; d < 4; d++) {
        int nx = cx + dx[d], ny = cy + dy[d];
        if (nx >= 0 && nx < cw && ny >= 0 && ny < ch && !visited[ny][nx]) options[n++] = d;
      }
      if (n == 0) { sp--; continue; }

      int d = options[random(0, n)];
      int nx = cx + dx[d], ny = cy + dy[d];
      visited[ny][nx] = true;
      stX[sp] = nx; stY[sp] = ny; sp++;
    }

    if (sp > bestLen) {
      bestLen = sp;
      for (int i = 0; i < sp; i++) { bestX[i] = stX[i]; bestY[i] = stY[i]; }
    }
  }

  pathCount = 0;
  for (int i = 0; i < bestLen && pathCount < MAX_PATH; i++) {
    pathX[pathCount] = BOARD_X0 + (bestX[i] + 0.5f) * cellW;
    pathY[pathCount] = BOARD_Y0 + (bestY[i] + 0.5f) * cellH;
    pathCount++;
  }

  startX = pathX[0];
  startY = pathY[0];
  goalX = pathX[pathCount - 1];
  goalY = pathY[pathCount - 1];

  // Loecher zufaellig verteilen - aber nie auf dem Weg
  float keep = HOLE_R + BALL_R + L.margin;
  holeCount = 0;

  for (int tries = 0; tries < 4000 && holeCount < L.holes; tries++) {

    float hx = random(BOARD_X0 + 7, BOARD_X1 - 6);
    float hy = random(BOARD_Y0 + 7, BOARD_Y1 - 6);

    if (distToPath(hx, hy) < keep) continue;

    bool ok = true;
    for (int i = 0; i < holeCount; i++) {
      float ddx = holeX[i] - hx, ddy = holeY[i] - hy;
      if (ddx * ddx + ddy * ddy < (HOLE_R * 2 + 3) * (HOLE_R * 2 + 3)) { ok = false; break; }
    }
    if (!ok) continue;

    holeX[holeCount] = hx;
    holeY[holeCount] = hy;
    holeCount++;
  }

  resetBoardRun();
}

// Kugel zurueck an den Start, Zeit und Fehler auf 0 (gleiches Brett)
void resetBoardRun() {

  ballX = startX;
  ballY = startY;
  ballVX = 0;
  ballVY = 0;
  boardWon = false;
  boardTimerRunning = false;
  boardTime = 0;
  boardFalls = 0;
  fallUntil = 0;
  boardNewRecord = false;
}

// NEU 10.8: Rekorde im Speicher (bleiben nach dem Ausschalten)
void saveRecord(int li) {
  char key[8];
  snprintf(key, sizeof(key), "best%d", li);
  prefs.putUInt(key, boardBest[li]);
}

void loadRecords() {
  for (int i = 0; i < BOARD_LEVEL_COUNT; i++) {
    char key[8];
    snprintf(key, sizeof(key), "best%d", i);
    boardBest[i] = prefs.getUInt(key, 0);
  }
}

void clearRecords() {
  for (int i = 0; i < BOARD_LEVEL_COUNT; i++) {
    boardBest[i] = 0;
    saveRecord(i);
  }
}

void startBoard(int level) {
  boardLevel = level;
  generateBoard();

  // NEU 10.8: aktuellen Rekord kurz zeigen
  uint32_t best = boardBest[boardLevelIndex()];
  if (best > 0) {
    char t[16], buf[24];
    boardTimeText(best, t, sizeof(t));
    snprintf(buf, sizeof(buf), "Rekord L%d: %s", boardLevel + 1, t);
    showToast(buf);
  }
}

void boardTimeText(uint32_t ms, char* buf, int size) {
  snprintf(buf, size, "%lu.%lu s", (unsigned long)(ms / 1000), (unsigned long)((ms % 1000) / 100));
}

void drawBoard() {

  uint32_t now = millis();

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  // Level, Zeit, Fehler oben in der Mitte
  char buf[40];
  char t[16];
  uint32_t shown = boardWon ? boardTime : (boardTimerRunning ? now - boardStartTime : 0);
  boardTimeText(shown, t, sizeof(t));
  snprintf(buf, sizeof(buf), "L%d  %s  x%d", boardLevel + 1, t, boardFalls);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 5);

  // Brett (Holz-Optik) mit Rand
  canvas.fillRect(BOARD_X0, BOARD_Y0, BOARD_X1 - BOARD_X0, BOARD_Y1 - BOARD_Y0, 0x8A22);
  canvas.drawRect(BOARD_X0 - 1, BOARD_Y0 - 1, BOARD_X1 - BOARD_X0 + 2, BOARD_Y1 - BOARD_Y0 + 2, 0x5140);

  // Hilfslinie (gestrichelt)
  for (int i = 0; i + 1 < pathCount; i++) {
    float sx = pathX[i], sy = pathY[i], ex = pathX[i + 1], ey = pathY[i + 1];
    float len = sqrtf((ex - sx) * (ex - sx) + (ey - sy) * (ey - sy));
    int steps = (int)(len / 6);
    for (int k = 0; k < steps; k += 2) {
      float a = (float)k / steps, b = (float)(k + 1) / steps;
      canvas.drawLine(sx + (ex - sx) * a, sy + (ey - sy) * a, sx + (ex - sx) * b, sy + (ey - sy) * b, 0xC4A8);
    }
  }

  // Start + Ziel
  canvas.drawCircle((int)startX, (int)startY, 7, TFT_WHITE);
  canvas.fillCircle((int)goalX, (int)goalY, 8, TFT_GREEN);
  canvas.drawCircle((int)goalX, (int)goalY, 8, TFT_DARKGREEN);

  // Loecher
  for (int i = 0; i < holeCount; i++) {
    canvas.fillCircle((int)holeX[i], (int)holeY[i], (int)HOLE_R, TFT_BLACK);
    canvas.drawCircle((int)holeX[i], (int)holeY[i], (int)HOLE_R, 0x5140);
  }

  // Kugel (beim Hineinfallen kleiner werdend)
  if (fallUntil != 0) {
    float f = (float)(fallUntil - now) / 500.0f;
    if (f < 0) f = 0;
    int r = (int)(BALL_R * f);
    if (r > 0) canvas.fillCircle((int)fallX, (int)fallY, r, TFT_LIGHTGREY);
  } else {
    canvas.fillCircle((int)ballX, (int)ballY, (int)BALL_R, TFT_LIGHTGREY);
    canvas.fillCircle((int)ballX - 1, (int)ballY - 1, 1, TFT_WHITE);
  }

  if (boardWon) {

    canvas.fillRoundRect(40, 30, 160, 78, 8, TFT_BLACK);
    canvas.drawRoundRect(40, 30, 160, 78, 8, TFT_GREEN);

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_GREEN);
    boardTimeText(boardTime, t, sizeof(t));
    snprintf(buf, sizeof(buf), "ZIEL! %s", t);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 37);

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    snprintf(buf, sizeof(buf), "Reingefallen: %d mal", boardFalls);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 58);

    if (boardNewRecord) {
      canvas.setTextColor(TFT_YELLOW);
      snprintf(buf, sizeof(buf), "NEUER REKORD!");
    } else {
      boardTimeText(boardBest[boardLevelIndex()], t, sizeof(t));
      snprintf(buf, sizeof(buf), "Rekord: %s", t);
    }
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 70);

    canvas.setTextColor(TFT_CYAN);
    const char* h = "M5: naechstes Level";
    canvas.drawString(h, (240 - canvas.textWidth(h)) / 2, 84);
    const char* h2 = "B: gleiches nochmal";
    canvas.drawString(h2, (240 - canvas.textWidth(h2)) / 2, 95);
  }

  drawToast();
  canvas.pushSprite(0, 0);
}

void updateBoard() {

  uint32_t now = millis();
  if (now < nextBoardFrame) return;
  nextBoardFrame = now + 16;   // ca. 60 Bilder pro Sekunde

  if (boardWon) return;

  // Kugel faellt gerade -> danach zurueck an den Start (Zeit laeuft weiter!)
  if (fallUntil != 0) {
    if (now >= fallUntil) {
      fallUntil = 0;
      ballX = startX;
      ballY = startY;
      ballVX = 0;
      ballVY = 0;
    }
    drawBoard();
    return;
  }

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float sx = ay;   // im Test bestaetigt (10.4, Steuerung 1)
  float sy = ax;

  // kleine Neigung ignorieren (Stick liegt fast flach)
  if (fabsf(sx) < 0.04f) sx = 0;
  if (fabsf(sy) < 0.04f) sy = 0;

  ballVX = (ballVX + sx * BOARD_TILT_SPEED) * 0.95f;
  ballVY = (ballVY + sy * BOARD_TILT_SPEED) * 0.95f;

  const float maxV = 3.0f;
  if (ballVX > maxV) ballVX = maxV;
  if (ballVX < -maxV) ballVX = -maxV;
  if (ballVY > maxV) ballVY = maxV;
  if (ballVY < -maxV) ballVY = -maxV;

  // Zeit laeuft ab der ersten Bewegung
  if (!boardTimerRunning && (fabsf(ballVX) > 0.2f || fabsf(ballVY) > 0.2f)) {
    boardTimerRunning = true;
    boardStartTime = now;
  }

  ballX += ballVX;
  ballY += ballVY;

  // Am Rand abprallen
  if (ballX < BOARD_X0 + BALL_R) { ballX = BOARD_X0 + BALL_R; ballVX = -ballVX * 0.3f; }
  if (ballX > BOARD_X1 - BALL_R) { ballX = BOARD_X1 - BALL_R; ballVX = -ballVX * 0.3f; }
  if (ballY < BOARD_Y0 + BALL_R) { ballY = BOARD_Y0 + BALL_R; ballVY = -ballVY * 0.3f; }
  if (ballY > BOARD_Y1 - BALL_R) { ballY = BOARD_Y1 - BALL_R; ballVY = -ballVY * 0.3f; }

  // Ins Loch gefallen? (Mitte der Kugel ueber dem Loch)
  for (int i = 0; i < holeCount; i++) {
    float ddx = ballX - holeX[i], ddy = ballY - holeY[i];
    if (ddx * ddx + ddy * ddy < HOLE_R * HOLE_R) {
      boardFalls++;
      fallUntil = now + 500;
      fallX = holeX[i];
      fallY = holeY[i];
      PLAY(SND_FALL);
      drawBoard();
      return;
    }
  }

  // Ziel erreicht?
  float gdx = ballX - goalX, gdy = ballY - goalY;
  if (gdx * gdx + gdy * gdy < 6.0f * 6.0f) {

    boardWon = true;
    boardTime = boardTimerRunning ? now - boardStartTime : 0;

    int li = boardLevelIndex();
    if (boardBest[li] == 0 || boardTime < boardBest[li]) {
      boardBest[li] = boardTime;
      boardNewRecord = true;
      saveRecord(li);   // NEU 10.8: dauerhaft speichern
    }
    interact(8);  // NEU 10.7
    PLAY(SND_PASCH);
  }

  drawBoard();
}


// =================================
// NEU 10.6: MUENZWURF (Kopf oder Zahl)
// =================================

bool coinFlipping = false;
bool coinFlipped = false;
bool coinHeads = true;          // true = KOPF
uint32_t coinFlipStart = 0;
uint32_t nextCoinFrame = 0;
int kopfCount = 0, zahlCount = 0;

const uint32_t COIN_FLIP_TIME = 1400;
const Note SND_COIN[] = {{1800, 40}, {2400, 120}};

// Muenze zeichnen; w = sichtbare Breite (fuer die Dreh-Animation)
void drawCoin(int cx, int cy, int w, bool heads) {

  const int r = 40;
  if (w < 2) w = 2;

  canvas.fillEllipse(cx, cy, w, r, 0xFDA0);      // gold
  canvas.drawEllipse(cx, cy, w, r, 0xB3A0);
  canvas.drawEllipse(cx, cy, w * 85 / 100, r * 85 / 100, 0xB3A0);

  if (w < 18) return;  // zu schmal fuer ein Bild

  if (heads) {
    // KOPF = Bros Gesicht
    int ew = w * 22 / 40;
    canvas.fillRoundRect(cx - ew / 2 - ew / 2 - 2, cy - 14, ew / 2 + 2, 18, 4, 0x6200);
    canvas.fillRoundRect(cx + 2, cy - 14, ew / 2 + 2, 18, 4, 0x6200);
    canvas.fillRect(cx - ew / 3, cy + 14, ew * 2 / 3, 3, 0x6200);
  } else {
    // ZAHL = grosse 1
    canvas.setTextSize(4);
    canvas.setTextColor(0x6200);
    canvas.drawString("1", cx - canvas.textWidth("1") / 2, cy - 15);
  }
}

void drawCoinScreen() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  const int cx = 120, cy = 66;

  if (coinFlipping) {

    uint32_t t = millis() - coinFlipStart;
    float phase = t * 0.025f;                       // Drehung
    float c = cosf(phase);
    int hop = (int)(sinf((float)t / COIN_FLIP_TIME * 3.14159f) * 14);  // hochspringen
    drawCoin(cx, cy - hop, (int)(fabsf(c) * 40), c >= 0);

  } else {

    drawCoin(cx, cy, 40, coinFlipped ? coinHeads : true);
  }

  canvas.setTextSize(2);

  if (coinFlipped && !coinFlipping) {
    const char* res = coinHeads ? "KOPF" : "ZAHL";
    canvas.setTextColor(TFT_YELLOW);
    canvas.drawString(res, 8, 58);

    char buf[16];
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    snprintf(buf, sizeof(buf), "Kopf: %d", kopfCount);
    canvas.drawString(buf, 236 - canvas.textWidth(buf), 54);
    snprintf(buf, sizeof(buf), "Zahl: %d", zahlCount);
    canvas.drawString(buf, 236 - canvas.textWidth(buf), 68);
  }

  if (!coinFlipped && !coinFlipping) {
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_CYAN);
    canvas.drawString("M5 oder", 8, 56);
    canvas.drawString("schuetteln", 8, 68);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY);
  const char* hint = "M5 lang: zurueck";
  canvas.drawString(hint, (240 - canvas.textWidth(hint)) / 2, 124);
  canvas.setTextColor(TFT_CYAN);

  drawToast();
  canvas.pushSprite(0, 0);
}

void startCoinFlip() {

  if (coinFlipping) return;
  interact(3);  // NEU 10.7
  coinFlipping = true;
  coinFlipStart = millis();
  nextCoinFrame = 0;
}

void updateCoin() {

  if (!coinFlipping) return;

  uint32_t now = millis();

  if (now - coinFlipStart >= COIN_FLIP_TIME) {

    coinFlipping = false;
    coinFlipped = true;
    coinHeads = random(0, 2) == 0;
    if (coinHeads) kopfCount++; else zahlCount++;
    PLAY(SND_COIN);
    imuIgnoreUntil = now + 800;
    drawCoinScreen();

  } else if (now >= nextCoinFrame) {

    nextCoinFrame = now + 30;
    drawCoinScreen();
  }
}

// =================================
// NEU 11.0: AUTOMAT (einarmiger Bandit, eigene BRO-Version)
// =================================

enum SlotSymbol { SYM_KIRSCHE, SYM_ZITRONE, SYM_GLOCKE, SYM_STERN, SYM_SIEBEN, SYM_BRO };

// Walze: haeufige Symbole oefter drauf, BRO-Kopf nur einmal (Hauptgewinn)
const uint8_t SLOT_STRIP[] = {
  SYM_KIRSCHE, SYM_ZITRONE, SYM_GLOCKE, SYM_KIRSCHE, SYM_STERN, SYM_ZITRONE,
  SYM_SIEBEN, SYM_KIRSCHE, SYM_GLOCKE, SYM_ZITRONE, SYM_STERN, SYM_BRO
};
const int SLOT_N = sizeof(SLOT_STRIP);
const int SLOT_PAY[] = {5, 8, 12, 15, 30, 50};   // Gewinn bei 3 gleichen
const char* SLOT_NAMES[] = {"KIRSCHEN", "ZITRONEN", "GLOCKEN", "STERNE", "SIEBEN", "JACKPOT"};

const int SLOT_START_COINS = 50;
const int SLOT_GIFT = 20;          // wenn das Konto leer ist
const int SLOT_PITCH = 46;         // Abstand der Symbole auf der Walze
const int SLOT_REEL_X[] = {14, 86, 158};
const int SLOT_REEL_Y = 19, SLOT_REEL_W = 68, SLOT_REEL_H = 74;

const Note SND_SLOT_STOP[] = {{1200, 30}, {800, 30}};
const Note SND_SLOT_PAIR[] = {{1000, 60}, {1300, 90}};
const Note SND_SLOT_WIN[]  = {{1047, 80}, {1319, 80}, {1568, 80}, {2093, 220}};
const Note SND_JACKPOT[]   = {{1047, 90}, {1319, 90}, {1568, 90}, {2093, 150}, {0, 60},
                              {1568, 90}, {2093, 90}, {2637, 90}, {3136, 300}};
const Note SND_SLOT_LOSE[] = {{500, 90}, {400, 160}};

int slotCoins = SLOT_START_COINS;
float slotPos[3] = {0, 4, 8};
int slotTarget[3] = {0, 4, 8};
bool slotStopped[3] = {true, true, true};
uint32_t slotStopAt[3] = {0, 0, 0};
bool slotSpinning = false;
uint32_t slotLastFrame = 0;
uint32_t nextSlotTick = 0;
int slotResult = -2;               // -2 noch nicht gespielt, -1 nichts, 0 Paar, 1 drei gleiche
int slotWinSym = 0;
int slotWin = 0;
bool slotCheer = false;            // nach Gewinn freut sich BRO beim Zurueckgehen

void loadSlotCoins() {
  slotCoins = prefs.getInt("slotcoins", SLOT_START_COINS);
}

void saveSlotCoins() {
  prefs.putInt("slotcoins", slotCoins);
}

// Stern mit 5 Zacken
void drawStar(int cx, int cy, int ro, int ri, uint16_t color) {

  int px[10], py[10];
  for (int i = 0; i < 10; i++) {
    float a = -1.5708f + i * 0.6283f;
    int r = (i % 2 == 0) ? ro : ri;
    px[i] = cx + (int)(cosf(a) * r);
    py[i] = cy + (int)(sinf(a) * r);
  }
  for (int i = 0; i < 10; i++) {
    int j = (i + 1) % 10;
    canvas.fillTriangle(cx, cy, px[i], py[i], px[j], py[j], color);
  }
}

void drawSlotSymbol(int sym, int cx, int cy) {

  switch (sym) {

    case SYM_KIRSCHE:
      canvas.drawLine(cx - 8, cy + 4, cx + 2, cy - 14, 0x2589);
      canvas.drawLine(cx - 7, cy + 4, cx + 3, cy - 14, 0x2589);
      canvas.drawLine(cx + 9, cy + 6, cx + 2, cy - 14, 0x2589);
      canvas.drawLine(cx + 10, cy + 6, cx + 3, cy - 14, 0x2589);
      canvas.fillEllipse(cx + 8, cy - 14, 7, 3, 0x2589);          // Blatt
      canvas.fillCircle(cx - 8, cy + 8, 8, TFT_RED);
      canvas.fillCircle(cx + 9, cy + 10, 8, 0xD000);
      canvas.fillCircle(cx - 10, cy + 5, 2, TFT_WHITE);           // Glanz
      canvas.fillCircle(cx + 7, cy + 7, 2, TFT_WHITE);
      break;

    case SYM_ZITRONE:
      canvas.fillEllipse(cx, cy, 18, 13, TFT_YELLOW);
      canvas.fillCircle(cx - 18, cy, 3, TFT_YELLOW);
      canvas.fillCircle(cx + 18, cy, 3, TFT_YELLOW);
      canvas.drawEllipse(cx, cy, 18, 13, 0xC600);
      canvas.fillEllipse(cx - 6, cy - 5, 5, 2, TFT_WHITE);
      break;

    case SYM_GLOCKE:
      canvas.fillCircle(cx, cy - 6, 11, 0xFDA0);
      canvas.fillTriangle(cx - 11, cy - 6, cx + 11, cy - 6, cx + 17, cy + 10, 0xFDA0);
      canvas.fillTriangle(cx - 11, cy - 6, cx - 17, cy + 10, cx + 17, cy + 10, 0xFDA0);
      canvas.fillRoundRect(cx - 19, cy + 9, 38, 5, 2, 0xB3A0);
      canvas.fillCircle(cx, cy + 15, 4, 0xB3A0);                  // Kloeppel
      canvas.fillCircle(cx, cy - 19, 3, 0xB3A0);                  // Oese
      canvas.fillRect(cx - 6, cy - 10, 3, 12, TFT_WHITE);         // Glanz
      break;

    case SYM_STERN:
      drawStar(cx, cy, 20, 9, 0xFC00);
      drawStar(cx, cy, 13, 6, TFT_YELLOW);
      break;

    case SYM_SIEBEN:
      canvas.setTextSize(5);
      canvas.setTextColor(0x7800);
      canvas.drawString("7", cx - 12, cy - 18);
      canvas.setTextColor(TFT_RED);
      canvas.drawString("7", cx - 14, cy - 20);
      break;

    case SYM_BRO:
      // kleiner BRO-Kopf: Antenne, Kopf, Augen, Laecheln
      canvas.drawLine(cx, cy - 20, cx, cy - 14, TFT_CYAN);
      canvas.fillCircle(cx, cy - 21, 3, TFT_RED);
      canvas.fillRoundRect(cx - 21, cy - 14, 42, 32, 8, TFT_CYAN);
      canvas.fillRoundRect(cx - 17, cy - 10, 34, 24, 6, TFT_BLACK);
      canvas.fillRoundRect(cx - 12, cy - 6, 8, 11, 3, TFT_CYAN);
      canvas.fillRoundRect(cx + 4, cy - 6, 8, 11, 3, TFT_CYAN);
      canvas.fillRect(cx - 5, cy + 8, 10, 2, TFT_CYAN);
      break;
  }
}

void drawSlotReel(int r) {

  int x = SLOT_REEL_X[r];
  int y = SLOT_REEL_Y;
  int cx = x + SLOT_REEL_W / 2;
  int cy = y + SLOT_REEL_H / 2;

  canvas.fillRoundRect(x, y, SLOT_REEL_W, SLOT_REEL_H, 6, 0x10A2);
  canvas.setClipRect(x + 2, y + 2, SLOT_REEL_W - 4, SLOT_REEL_H - 4);

  float pos = slotPos[r];
  int base = (int)floorf(pos);
  float frac = pos - base;

  for (int k = -1; k <= 2; k++) {
    int idx = ((base + k) % SLOT_N + SLOT_N) % SLOT_N;
    int sy = cy + (int)((frac - k) * SLOT_PITCH);
    drawSlotSymbol(SLOT_STRIP[idx], cx, sy);
  }

  canvas.clearClipRect();

  // Gewinn-Rahmen um die Walze
  bool hit = !slotSpinning && slotResult == 1;
  uint16_t frame = hit ? ((millis() / 150) % 2 ? TFT_YELLOW : TFT_RED) : 0x8410;
  canvas.drawRoundRect(x, y, SLOT_REEL_W, SLOT_REEL_H, 6, frame);
  canvas.drawRoundRect(x + 1, y + 1, SLOT_REEL_W - 2, SLOT_REEL_H - 2, 5, frame);
}

void drawSlotScreen() {

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  for (int r = 0; r < 3; r++) {
    drawSlotReel(r);
  }

  // Gewinnlinie: Pfeile links und rechts
  int ly = SLOT_REEL_Y + SLOT_REEL_H / 2;
  canvas.fillTriangle(2, ly - 6, 2, ly + 6, 10, ly, TFT_RED);
  canvas.fillTriangle(237, ly - 6, 237, ly + 6, 229, ly, TFT_RED);

  canvas.setTextSize(2);
  char buf[28];

  if (slotSpinning) {

    canvas.setTextColor(TFT_CYAN);
    const char* t = "...";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 97);

  } else if (slotResult == 1) {

    snprintf(buf, sizeof(buf), "%s +%d", SLOT_NAMES[slotWinSym], slotWin);
    canvas.setTextColor((millis() / 200) % 2 ? TFT_YELLOW : TFT_ORANGE);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 97);

  } else if (slotResult == 0) {

    canvas.setTextColor(TFT_GREEN);
    const char* t = "Paar! +1";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 97);

  } else if (slotResult == -1) {

    canvas.setTextColor(TFT_LIGHTGREY);
    const char* t = "Schade!";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 97);

  } else {

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_CYAN);
    const char* t = "M5 druecken oder schuetteln";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 101);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  snprintf(buf, sizeof(buf), "Muenzen: %d", slotCoins);
  canvas.drawString(buf, 8, 114);
  canvas.setTextColor(TFT_DARKGREY);
  const char* hint = "M5 lang: zurueck";
  canvas.drawString(hint, 232 - canvas.textWidth(hint), 125);   // 11.0: gleiche Zeile wie "Einsatz 1"
  canvas.drawString("Einsatz 1", 8, 125);
  canvas.setTextColor(TFT_CYAN);

  drawToast();
  canvas.pushSprite(0, 0);
}

void startSlotSpin() {

  if (slotSpinning) return;
  interact(3);

  if (slotCoins < 1) {
    slotCoins = SLOT_GIFT;
    showToast("BRO schenkt dir 20 Muenzen!");
  }
  slotCoins--;
  saveSlotCoins();

  uint32_t now = millis();
  for (int r = 0; r < 3; r++) {
    slotTarget[r] = random(0, SLOT_N);
    slotStopped[r] = false;
    slotStopAt[r] = now + 900 + r * 450 + random(0, 150);   // Walzen stoppen nacheinander
  }
  slotSpinning = true;
  slotResult = -2;
  slotLastFrame = now;
  nextSlotTick = 0;
}

void finishSlotSpin() {

  uint32_t now = millis();
  int a = SLOT_STRIP[slotTarget[0]];
  int b = SLOT_STRIP[slotTarget[1]];
  int c = SLOT_STRIP[slotTarget[2]];

  slotSpinning = false;
  slotWin = 0;

  if (a == b && b == c) {

    slotResult = 1;
    slotWinSym = a;
    slotWin = SLOT_PAY[a];
    slotCheer = true;
    interact(10);
    if (a == SYM_BRO || a == SYM_SIEBEN) {
      PLAY(SND_JACKPOT);
      slotLedUntil = now + 4000;
    } else {
      PLAY(SND_SLOT_WIN);
      slotLedUntil = now + 1500;
    }

  } else if (a == b || b == c || a == c) {

    slotResult = 0;
    slotWin = 1;
    PLAY(SND_SLOT_PAIR);

  } else {

    slotResult = -1;
    PLAY(SND_SLOT_LOSE);
  }

  slotCoins += slotWin;
  if (slotCoins > 9999) slotCoins = 9999;
  saveSlotCoins();
  imuIgnoreUntil = now + 800;
  drawSlotScreen();
}

void updateSlot() {

  uint32_t now = millis();

  if (!slotSpinning) {
    // Gewinn blinkt noch eine Weile
    if (slotResult == 1 && now - slotLastFrame >= 100) {
      slotLastFrame = now;
      drawSlotScreen();
    }
    return;
  }

  if (now - slotLastFrame < 25) return;

  float dt = (now - slotLastFrame) / 1000.0f;
  slotLastFrame = now;

  for (int r = 0; r < 3; r++) {

    if (slotStopped[r]) continue;

    if (now >= slotStopAt[r]) {
      slotStopped[r] = true;
      slotPos[r] = slotTarget[r];
      PLAY(SND_SLOT_STOP);
      nextSlotTick = now + 150;
    } else {
      slotPos[r] += 14.0f * dt;     // 14 Symbole pro Sekunde
      if (slotPos[r] >= SLOT_N) slotPos[r] -= SLOT_N;
    }
  }

  if (now >= nextSlotTick) {
    nextSlotTick = now + 110;
    PLAY(SND_TICK);
  }

  if (slotStopped[0] && slotStopped[1] && slotStopped[2]) {
    finishSlotSpin();
  } else {
    drawSlotScreen();
  }
}

// =================================
// NEU 10.7: NEUE GESICHTER + LEBEN
// =================================

// ^ ^ Augen, rote Baeckchen, grosses Lachen
void drawHappyFace() {

  for (int eye = 0; eye < 2; eye++) {
    int startX = (eye == 0) ? 42 : 137;
    for (int i = 0; i < 60; i++) {
      float c1 = ((float)i / 60 - 0.5f) * 2.0f;
      float c2 = ((float)(i + 1) / 60 - 0.5f) * 2.0f;
      int y1 = 74 - (int)(18 * (1.0f - c1 * c1));
      int y2 = 74 - (int)(18 * (1.0f - c2 * c2));
      for (int t = 0; t < 4; t++) {
        canvas.drawLine(startX + i, y1 + t, startX + i + 1, y2 + t, TFT_CYAN);
      }
    }
  }
  canvas.fillEllipse(55, 92, 10, 5, 0xF8B2);
  canvas.fillEllipse(185, 92, 10, 5, 0xF8B2);

  for (int t = 0; t < 3; t++) {
    canvas.drawLine(102, 102 + t, 120, 114 + t, TFT_CYAN);
    canvas.drawLine(120, 114 + t, 138, 102 + t, TFT_CYAN);
  }
}

// > < Augen (zu laut!)
void drawLoudFace() {

  for (int t = -2; t <= 2; t++) {
    canvas.drawLine(48, 48 + t, 92, 67 + t, TFT_CYAN);
    canvas.drawLine(92, 67 + t, 48, 86 + t, TFT_CYAN);
    canvas.drawLine(192, 48 + t, 148, 67 + t, TFT_CYAN);
    canvas.drawLine(148, 67 + t, 192, 86 + t, TFT_CYAN);
  }
  // Zickzack-Mund
  for (int x = 104; x < 136; x += 8) {
    canvas.drawLine(x, 112, x + 4, 107, TFT_CYAN);
    canvas.drawLine(x + 4, 107, x + 8, 112, TFT_CYAN);
  }
}

// NEU 10.8: Gaehnen - Augen zugekniffen, Mund geht weit auf und wieder zu
void drawYawnFace() {

  uint32_t t = millis() - reactionStart;
  float open = sinf(3.14159f * min(1.0f, t / 2400.0f));   // 0 -> 1 -> 0

  for (int eye = 0; eye < 2; eye++) {
    int startX = (eye == 0) ? 45 : 135;
    for (int i = 0; i < 60; i++) {
      float c1 = ((float)i / 60 - 0.5f) * 2.0f;
      float c2 = ((float)(i + 1) / 60 - 0.5f) * 2.0f;
      int y1 = 64 + (int)(6 * c1 * c1) - (int)(open * 4);
      int y2 = 64 + (int)(6 * c2 * c2) - (int)(open * 4);
      canvas.drawLine(startX + i, y1, startX + i + 1, y2, TFT_CYAN);
      canvas.drawLine(startX + i, y1 + 1, startX + i + 1, y2 + 1, TFT_CYAN);
    }
  }

  int h = 3 + (int)(open * 16);
  canvas.fillEllipse(120, 104, 8 + (int)(open * 6), h, TFT_CYAN);
  if (h > 4) canvas.fillEllipse(120, 104, 5 + (int)(open * 5), h - 3, TFT_BLACK);
}

// NEU 10.8: Strecken - erst Augen reiben, dann gross und wach
void drawStretchFace() {

  uint32_t t = millis() - reactionStart;

  if (t < 1100) {

    // Augen zu, kleine Faeuste reiben
    canvas.fillRoundRect(38, 65, 70, 7, 3, TFT_CYAN);
    canvas.fillRoundRect(133, 65, 70, 7, 3, TFT_CYAN);
    float a = t / 70.0f;
    int fx = (int)(cosf(a) * 9), fy = (int)(sinf(a) * 5);
    canvas.fillCircle(72 + fx, 82 + fy, 11, TFT_CYAN);
    canvas.fillCircle(167 - fx, 82 + fy, 11, TFT_CYAN);
    canvas.drawCircle(72 + fx, 82 + fy, 11, TFT_BLACK);
    canvas.drawCircle(167 - fx, 82 + fy, 11, TFT_BLACK);
    canvas.drawLine(112, 110, 128, 110, TFT_CYAN);

  } else {

    // weit offene Augen, "Aaah"-Mund
    canvas.fillRoundRect(35, 34, 75, 64, 18, TFT_CYAN);
    canvas.fillRoundRect(130, 34, 75, 64, 18, TFT_CYAN);
    canvas.fillCircle(72, 66, 12, TFT_BLACK);
    canvas.fillCircle(167, 66, 12, TFT_BLACK);
    canvas.fillCircle(76, 61, 4, TFT_WHITE);
    canvas.fillCircle(171, 61, 4, TFT_WHITE);
    canvas.fillEllipse(120, 112, 7, 5, TFT_CYAN);
    canvas.fillEllipse(120, 112, 4, 3, TFT_BLACK);
  }
}

// kleine Musiknote
void drawNote(int x, int y, uint16_t color) {
  canvas.fillEllipse(x, y, 4, 3, color);
  canvas.fillRect(x + 3, y - 12, 2, 12, color);
  canvas.fillRect(x + 3, y - 12, 6, 2, color);
}

// Sprechblase oben in der Mitte
void drawBubble(const char* text) {

  if (faceToPortrait) {          // 11.5: hochkant eigene Sprechblase
    portraitBubble = text;
    return;
  }

  canvas.setTextSize(1);
  int w = canvas.textWidth(text) + 14;
  int x = (240 - w) / 2;
  canvas.fillRoundRect(x, 17, w, 16, 6, TFT_WHITE);
  canvas.fillTriangle(116, 32, 124, 32, 120, 38, TFT_WHITE);
  canvas.setTextColor(TFT_BLACK);
  canvas.drawString(text, x + 7, 21);
  canvas.setTextColor(TFT_CYAN);
}

// NEU 11.5: Sprechblase hochkant (oben, bis zu 3 Zeilen)
void drawBubblePortrait(const char* text) {

  canvas.setTextSize(1);
  const int maxChars = 19;
  char lines[3][24];
  int n = 0;
  const char* p = text;

  while (*p && n < 3) {
    while (*p == ' ') p++;
    int len = strlen(p);
    int take = len;
    if (len > maxChars) {
      take = maxChars;
      while (take > 0 && p[take] != ' ') take--;   // am Leerzeichen umbrechen
      if (take == 0) take = maxChars;
    }
    memcpy(lines[n], p, take);
    lines[n][take] = 0;
    n++;
    p += take;
  }
  if (n == 0) return;

  int h = n * 10 + 6;
  int top = PORTRAIT_BUBBLE_BOTTOM - 6 - h;   // Sprechblase sitzt direkt ueber den Augen
  canvas.fillRoundRect(4, top, 127, h, 6, TFT_WHITE);
  canvas.fillTriangle(63, top + h - 1, 71, top + h - 1, 67, top + h + 5, TFT_WHITE);
  canvas.setTextColor(TFT_BLACK);
  for (int i = 0; i < n; i++) {
    canvas.drawString(lines[i], 67 - canvas.textWidth(lines[i]) / 2, top + 4 + i * 10);
  }
  canvas.setTextColor(TFT_CYAN);
}

// NEU 11.5: das quer gezeichnete Gesicht schmaler und hoeher ins Hochkant-Bild setzen
void finishPortraitFace() {

  faceToPortrait = false;
  cv = &canvasP;

  canvas.fillSprite(TFT_BLACK);
  canvasL.pushRotateZoom(&canvasP, 67.5f, PORTRAIT_FACE_Y, 0.0f, 0.66f, 1.1f);
  if (portraitQuestion) {   // NEU 13.1: gerade, oben rechts ueber den Augen
    canvas.setTextSize(3);
    canvas.setTextColor(TFT_CYAN);
    canvas.drawString("?", 104, 44 + (int)lroundf(sinf(millis() / 300.0f) * 3));
    canvas.setTextSize(1);
  }
  portraitQuestion = false;
  drawHeader();
  if (portraitBubble) drawBubblePortrait(portraitBubble);
  portraitBubble = nullptr;
  drawToast();
  canvas.pushSprite(0, 0);

  cv = &canvasL;
}

// Beschaeftigung -> bessere Laune
void interact(float amount) {

  lastInteraction = millis();
  mood += amount;
  if (mood > 100) mood = 100;
  if (act != ACT_NONE) {
    act = ACT_NONE;  // er hoert auf mit seiner Aktion
    nextLifeAct = millis() + random(LIFE_ACT_MIN, LIFE_ACT_MAX);
  }
}

void startLifeAct(LifeAct a) {

  uint32_t now = millis();
  act = a;
  actStart = now;
  dozeSnapped = false;

  switch (a) {
    case ACT_WHISTLE:
      actUntil = now + 3200;
      if (random(0, 2) == 0) PLAY(SND_WHISTLE1); else PLAY(SND_WHISTLE2);
      break;
    case ACT_LOOKAROUND:
      actUntil = now + 2400;
      break;
    case ACT_DOZE:
      actUntil = now + 2900;
      break;
    case ACT_ASKPLAY:
      actUntil = now + 6000;
      PLAY(SND_ASK);
      break;
    case ACT_POUT:
      actUntil = now + 3000;
      PLAY(SND_POUT);
      say("Hmpf!", 3000);   // NEU 10.8
      break;
    default:
      break;
  }
}

// Laune, Langeweile, eigene Aktionen
void updateLife() {

  uint32_t now = millis();

  // Laune sinkt langsam, wenn sich keiner mit ihm beschaeftigt
  if (now >= nextMoodTick) {
    nextMoodTick = now + 60000;
    if (now - lastInteraction > 60000) {
      mood -= 2;
      // am PC hat er Gesellschaft -> wird nicht gelangweilt
      float minMood = (desktopMode && isPcOnline()) ? 40 : 0;
      if (mood < minMood) mood = minMood;
    }
  }

  bool allowed = screen == SCREEN_FACE && reaction == REACT_NONE &&
                 (state == ACTIVE || state == LOOK) && !musicPlaying() &&   // 11.3: nicht beim Musikhoeren
                 !drinkAsking;                                              // 12.0: nicht waehrend der Trink-Frage

  if (!allowed) {
    act = ACT_NONE;
    if (nextLifeAct < now + 20000) nextLifeAct = now + 20000;
    return;
  }

  if (act != ACT_NONE) {

    // Umschauen: links, rechts, Mitte
    if (act == ACT_LOOKAROUND) {
      uint32_t t = now - actStart;
      lookY = 0;
      lookX = (t < 800) ? -12 : (t < 1600) ? 12 : 0;
    }

    // Einnicken: nach 2 s hochschrecken
    if (act == ACT_DOZE && !dozeSnapped && now - actStart >= 2000) {
      dozeSnapped = true;
      PLAY(SND_SURPRISED);
      say("Huch! Bin wach!", 1500);   // NEU 10.8
    }

    if (now >= actUntil) {

      LifeAct ended = act;
      act = ACT_NONE;

      if (ended == ACT_ASKPLAY) {
        // keiner wollte spielen -> beleidigt
        mood -= 5;
        if (mood < 0) mood = 0;
        startLifeAct(ACT_POUT);
        return;
      }

      uint32_t pause = random(LIFE_ACT_MIN, LIFE_ACT_MAX);
      if (mood < 30) pause = pause * 6 / 10;  // gelangweilt -> oefter
      if (desktopMode && isPcOnline()) pause *= 2;  // beim Arbeiten seltener stoeren
      nextLifeAct = now + pause;
    }
    return;
  }

  if (now < nextLifeAct || now - lastInteraction < BORED_AFTER) {
    return;
  }

  int r = random(0, 100);

  // NEU 11.3: morgens/abends muede -> oefter gaehnen
  float tired = dayTired();
  if (tired > 0.15f && r < 25) {
    struct tm tt;
    bool morning = getLocalTime(&tt, 0) && tt.tm_hour >= 5 && tt.tm_hour < 12;
    startReaction(REACT_YAWN, 2400);
    say(morning ? "Bin noch muede..." : "Bin schon muede...", 2400);
    nextLifeAct = now + random(LIFE_ACT_MIN, LIFE_ACT_MAX);
    return;
  }

  if (mood < 30) {
    if (r < 15) {
      say("Mir ist langweilig...", 3500);   // NEU 10.8
      nextLifeAct = now + random(LIFE_ACT_MIN, LIFE_ACT_MAX) * 6 / 10;
    }
    else if (r < 45) startLifeAct(ACT_ASKPLAY);
    else if (r < 70) startLifeAct(ACT_DOZE);
    else if (r < 85) startLifeAct(ACT_WHISTLE);
    else startLifeAct(ACT_LOOKAROUND);
  } else {
    if (r < 35) startLifeAct(ACT_WHISTLE);
    else if (r < 70) startLifeAct(ACT_LOOKAROUND);
    else if (r < 85) startLifeAct(ACT_ASKPLAY);
    else startLifeAct(ACT_DOZE);
  }
}

// NEU 11.3: Tagesform - morgens verschlafen, abends muede (0 = hellwach)
float dayTired() {

  struct tm t;
  if (!getLocalTime(&t, 0) || t.tm_year < (2024 - 1900)) return 0;
  float h = t.tm_hour + t.tm_min / 60.0f;
  if (h >= 6 && h < 9)   return 0.3f * (9 - h) / 3;    // morgens: wird langsam wach
  if (h >= 20 && h < 23) return 0.3f * (h - 20) / 3;   // abends: wird langsam muede
  if (h >= 23 || h < 6)  return 0.35f;                 // nachts
  return 0;
}

// NEU 11.3: alles lange still (keine Bewegung, keine Taste, kein Geraeusch)?
uint32_t stillFor() {

  uint32_t last = lastMotion;
  if (lastInteraction > last) last = lastInteraction;
  if (lastNoiseAt > last) last = lastNoiseAt;
  return millis() - last;
}

float drowsyLid() {

  if (desktopMode) return 0;   // am PC entscheidet der PC
  uint32_t s = stillFor();
  if (s < STILL_DROWSY) return 0;
  float f = (float)(s - STILL_DROWSY) / (float)(STILL_SLEEP - STILL_DROWSY);
  if (f > 1) f = 1;
  return 0.65f * f;
}

bool musicPlaying() {
  return millis() < musicUntil;
}

void drawFace() {

  applyRotation();   // NEU 11.5: quer oder hochkant, je nach Bildschirm

  if (screen == SCREEN_MAZE) {
    drawBoard();
    return;
  }

  if (screen == SCREEN_COIN) {
    drawCoinScreen();
    return;
  }

  if (screen == SCREEN_SLOT) {   // NEU 11.0
    drawSlotScreen();
    return;
  }

  if (screen == SCREEN_METEOR) {   // NEU 11.7
    drawMeteor();
    return;
  }

  if (screen == SCREEN_POTATO) {   // NEU 11.7
    drawPotatoScreen();
    return;
  }

  if (screen == SCREEN_FISH) {     // NEU 11.8
    drawFishScreen();
    return;
  }

  if (screen == SCREEN_LEVEL) {    // NEU 12.0
    drawLevelScreen();
    return;
  }

  if (screen == SCREEN_BRUSH) {    // NEU 12.0
    drawBrushScreen();
    return;
  }

  if (screen == SCREEN_MENU) {
    drawMenu();
    return;
  }

  if (screen == SCREEN_NETINFO) {  // NEU 13.0
    drawNetInfo();
    return;
  }

  if (screen == SCREEN_DICE) {
    drawDice();
    return;
  }

  if (screen == SCREEN_CLOCK) {
    drawClock();
    return;
  }

  if (screen == SCREEN_WEATHER) {
    drawWeather();
    return;
  }

  faceToPortrait = portraitNow();   // NEU 11.5
  portraitBubble = nullptr;
  portraitQuestion = false;

  canvas.fillSprite(TFT_BLACK);
  drawHeader();

  if (reaction == REACT_DIZZY) {

    drawDizzyFace();

  } else if (reaction == REACT_SURPRISED) {

    drawSurprisedFace();

  } else if (reaction == REACT_HAPPY) {

    drawHappyFace();

  } else if (reaction == REACT_LOUD) {

    drawLoudFace();

  } else if (reaction == REACT_YAWN) {

    drawYawnFace();

  } else if (reaction == REACT_STRETCH) {

    drawStretchFace();

  } else if (reaction == REACT_GIGGLE) {

    drawHappyFace();   // NEU 11.3: kichern = ^ ^ Augen

  } else if (reaction == REACT_UPSIDE) {

    drawLoudFace();    // NEU 11.3: > < Augen, beschwert sich

  } else if (state == IDLE) {

    drawSleepEyes();

    // NEU 10.7: Z's schweben langsam auf und ab
    float t = millis() / 600.0f;
    int z1 = (int)lroundf(sinf(t) * 2);
    int z2 = (int)lroundf(sinf(t + 1.0f) * 2);
    int z3 = (int)lroundf(sinf(t + 2.0f) * 2);

    canvas.setTextColor(TFT_CYAN);
    uint32_t nowZ = millis();

    if (nowZ >= sayStart && nowZ < sayUntil) {
      // NEU 11.8: Sprechblase da -> nur 2 Z, etwas tiefer, damit nichts ueberlappt
      canvas.setTextSize(2);
      canvas.setCursor(84, 46 + z1);
      canvas.print("Z");

      canvas.setTextSize(1);
      canvas.setCursor(104, 40 + z2);
      canvas.print("Z");

    } else {
      canvas.setTextSize(2);
      canvas.setCursor(82, 42 + z1);
      canvas.print("Z");

      canvas.setTextSize(1);
      canvas.setCursor(110, 34 + z2);
      canvas.print("Z");

      canvas.setCursor(130, 26 + z3);
      canvas.print("Z");
    }

  } else if (act == ACT_DOZE && dozeSnapped) {

    drawSurprisedFace();  // NEU 10.7: hochgeschreckt

  } else {

    // NEU 9.9: ANGRY = rote Augen
    uint16_t eyeColor = (state == ANGRY) ? TFT_RED : TFT_CYAN;

    int eyeHeight = 55;
    int eyeY = 40;

    if (state == LOOK) {
      eyeHeight = 43;
      eyeY = 46;
    }

    if (state == ANGRY) {
      eyeHeight = 30;
      eyeY = 53;
    }

    uint32_t now = millis();

    // NEU 10.7: Atmen
    int b = (int)lroundf(sinf(now / 650.0f) * 2.0f);
    eyeHeight += 2 * b;
    eyeY -= b;

    // NEU 10.7: Augenlider (gelangweilt, beleidigt, einnicken)
    float lid = 0;
    if (state != ANGRY) {
      if (mood < 30) lid = 0.35f;
      if (act == ACT_POUT) lid = 0.45f;
      if (act == ACT_DOZE) lid = 0.85f * (float)(now - actStart) / 2000.0f;
      // NEU 11.3: Tagesform und lange Stille machen die Augen schwer
      if (act == ACT_NONE) {
        float tl = dayTired();
        float dl = drowsyLid();
        if (dl > tl) tl = dl;
        if (tl > lid) lid = tl;
      }
    }

    // Pupillen
    int px = lookX, py = lookY;
    if (act == ACT_POUT) { px = 9; py = 5; }
    else if (mood < 30 && act == ACT_NONE && py < 3) py = 3;

    int cross = (now < crossUntil) ? 9 : 0;  // NEU 10.7: schielen

    // NEU 11.3: Musik -> Augen huepfen im Takt, Blick wechselt die Seite
    bool dancing = musicPlaying() && act == ACT_NONE && state != ANGRY;
    if (dancing) {
      uint32_t sinceBeat = now - lastBeatAt;
      int hop = sinceBeat < 300 ? (int)(7.0f * (300 - sinceBeat) / 300.0f) : 0;
      eyeY -= hop;
      px = 8 * beatSide;
      py = -hop / 2;
    }

    for (int eye = 0; eye < 2; eye++) {

      int x0 = (eye == 0) ? 35 : 130;
      int cx = (eye == 0) ? 72 : 167;
      bool closed = blinking || (now < winkUntil && winkEye == eye);

      if (closed) {
        canvas.fillRoundRect(x0 + 3, 65, 70, 7, 3, eyeColor);
        continue;
      }

      canvas.fillRoundRect(x0, eyeY, 75, eyeHeight, 18, eyeColor);

      int pupX = cx + px + (eye == 0 ? cross : -cross);
      int pupY = 67 + py;
      canvas.fillCircle(pupX, pupY, 12, TFT_BLACK);
      canvas.fillCircle(pupX + 4, pupY - 5, 4, TFT_WHITE);

      if (lid > 0.02f) {
        int lh = (int)(eyeHeight * lid);
        canvas.fillRect(x0 - 1, eyeY - 1, 77, lh + 1, TFT_BLACK);
        canvas.fillRect(x0 + 5, eyeY + lh - 1, 65, 2, eyeColor);
      }
    }

    if (state == ANGRY) {

      canvas.drawLine(35, 38, 105, 48, eyeColor);
      canvas.drawLine(35, 39, 105, 49, eyeColor);
      canvas.drawLine(135, 48, 205, 38, eyeColor);
      canvas.drawLine(135, 49, 205, 39, eyeColor);
    }

    if (dancing) {

      // NEU 11.3: Musik - kleines Laecheln + Noten
      canvas.drawLine(108, 105, 115, 110, TFT_CYAN);
      canvas.drawLine(115, 110, 122, 105, TFT_CYAN);
      uint32_t t = now;
      for (int n = 0; n < 2; n++) {
        int tt = (int)((t + n * 800) % 1600);
        int nx = (n == 0) ? 12 + tt / 160 : 212 - tt / 160;
        drawNote(nx, 120 - tt / 30, (n == 0) ? TFT_YELLOW : TFT_WHITE);
      }

    } else if (act == ACT_WHISTLE) {

      // NEU 10.7: Pfeif-Mund + Noten
      canvas.drawCircle(115, 109, 4, TFT_CYAN);
      canvas.drawCircle(115, 109, 3, TFT_CYAN);
      uint32_t t = now - actStart;
      for (int n = 0; n < 2; n++) {
        int tt = (int)((t + n * 700) % 1400);
        drawNote(132 + n * 14 + tt / 70, 112 - tt / 35, (n == 0) ? TFT_YELLOW : TFT_WHITE);
      }

    } else if (act == ACT_POUT) {

      canvas.drawLine(108, 112, 115, 108, TFT_CYAN);   // Schmollmund
      canvas.drawLine(115, 108, 122, 112, TFT_CYAN);

    } else if (mood < 30 && state != ANGRY) {

      canvas.drawLine(108, 109, 122, 109, TFT_CYAN);   // gelangweilt

    } else if ((state == ACTIVE || state == TYPING) && mood > 75) {

      for (int t = 0; t < 2; t++) {                    // gute Laune: breites Laecheln
        canvas.drawLine(103, 104 + t, 115, 112 + t, TFT_CYAN);
        canvas.drawLine(115, 112 + t, 127, 104 + t, TFT_CYAN);
      }

    } else if (state == ACTIVE || state == TYPING) {

      canvas.drawLine(108, 105, 115, 110, TFT_CYAN);
      canvas.drawLine(115, 110, 122, 105, TFT_CYAN);

    } else if (state == LOOK) {

      canvas.drawLine(108, 108, 122, 108, TFT_CYAN);

      // NEU 13.0: sucht dich -> Fragezeichen huepft
      // 13.1: hochkant wird es erst danach gerade gezeichnet (sonst abgeschnitten)
      if (faceToPortrait) {
        portraitQuestion = true;
      } else {
        canvas.setTextSize(3);
        canvas.setTextColor(TFT_CYAN);
        canvas.drawString("?", 214, 24 + (int)lroundf(sinf(now / 300.0f) * 3));
        canvas.setTextSize(1);
      }

    } else if (state == ANGRY) {

      canvas.drawLine(108, 112, 122, 112, eyeColor);
    }

  }

  // NEU 10.8: Sprechblase
  uint32_t nowB = millis();
  if (drinkAsking && reaction == REACT_NONE && state != IDLE) {
    drawBubble("Schluck Wasser?  B = Ja");   // NEU 12.0
  } else if (act == ACT_ASKPLAY && reaction == REACT_NONE && state != IDLE) {
    drawBubble("Spielen?  B = Ja");
  } else if (nowB >= sayStart && nowB < sayUntil) {
    drawBubble(sayText);
  }

  if (faceToPortrait) {   // NEU 11.5
    finishPortraitFace();
    return;
  }

  drawToast();
  canvas.pushSprite(0, 0);
}


// =================================
// ZUSTAENDE
// =================================

void setState(BuddyState newState) {

  if (state != newState) {

    BuddyState oldState = state;
    state = newState;
    blinking = false;

    lookX = 0;
    lookY = 0;

    uint32_t now = millis();

    nextBlink = now + 2500;
    nextLook = now + 1000;

    if (state == ANGRY) {
      angryUntil = now + 5000;
      PLAY(SND_ANGRY);
      say("Schon 2 Stunden... Pause?", 6000);   // NEU 10.8
      nextAngrySay = now + 3UL * 60 * 1000;
    }

    drawFace();

    // NEU 10.8: gaehnen beim Einschlafen, strecken beim Aufwachen
    if (!booting && screen == SCREEN_FACE) {
      if (state == IDLE) {
        startReaction(REACT_YAWN, 2400);
        say("Hoaaah...", 2400);
      } else if (oldState == IDLE) {
        startReaction(REACT_STRETCH, 2000);
        sayLater(greetingText(), 2000, 3500);
      }
    } else if (!booting && oldState == IDLE && state != IDLE) {
      PLAY(SND_WAKE);
    }
  }
}

void startReaction(Reaction r, uint32_t durationMs) {

  if (r != REACT_LOUD && r != REACT_YAWN && r != REACT_STRETCH && r != REACT_UPSIDE) {
    interact(4);  // NEU 10.7
  }

  reaction = r;
  reactionStart = millis();   // NEU 10.8
  reactionUntil = millis() + durationMs;
  dizzyPhase = 0;
  nextDizzyFrame = 0;

  if (r == REACT_DIZZY) PLAY(SND_DIZZY);
  if (r == REACT_SURPRISED) PLAY(SND_SURPRISED);
  if (r == REACT_HAPPY) PLAY(SND_HAPPY);
  if (r == REACT_YAWN) PLAY(SND_YAWN);         // NEU 10.8
  if (r == REACT_STRETCH) PLAY(SND_STRETCH);
  if (r == REACT_GIGGLE) PLAY(SND_GIGGLE);         // NEU 11.3
  if (r == REACT_UPSIDE) PLAY(SND_COMPLAIN);

  // NEU 10.8: passende Sprueche
  if (r == REACT_DIZZY) say("Uiii, alles dreht sich!", 4000);
  if (r == REACT_SURPRISED) say("Huch!", 2000);
  if (r == REACT_HAPPY) say("Juhu!", 3000);
  if (r == REACT_GIGGLE) {                         // NEU 11.3
    const char* g[] = {"Hihihi! Das kitzelt!", "Hahaha, hoer auf!", "Hihi! Nochmal!"};
    say(g[random(0, 3)], 2500);
  }

  drawFace();
}



// =================================
// NEU 9.9: BEWEGUNGSSENSOR
// =================================

void updateMotion() {

  if (!M5.Imu.update()) {
    return;
  }

  uint32_t now = millis();

  // NEU 10.4: Labyrinth liest die Neigung selbst
  if (screen == SCREEN_MAZE || screen == SCREEN_METEOR || screen == SCREEN_POTATO || screen == SCREEN_FISH ||
      screen == SCREEN_LEVEL || screen == SCREEN_BRUSH) {   // 11.7, 11.8, 12.0
    motionSpikes = 0;
    motionWindowStart = 0;
    return;
  }

  // NEU 10.2: Beim Wuerfeln reicht kraeftiges Schuetteln zum Wuerfeln
  if (screen == SCREEN_DICE || screen == SCREEN_COIN || screen == SCREEN_SLOT) {

    float ax, ay, az;
    M5.Imu.getAccel(&ax, &ay, &az);
    float deviation = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);

    // NEU 10.3: erst nach mehreren kraeftigen Ausschlaegen kurz hintereinander
    if (diceRolling || coinFlipping || slotSpinning || now < imuIgnoreUntil) {
      diceShakeCount = 0;
      motionWindowStart = 0;
      return;
    }

    if (diceShakeCount > 0 && now - diceShakeStart > DICE_SHAKE_WINDOW) {
      diceShakeCount = 0;  // zu langsam -> neu zaehlen
    }

    if (deviation > DICE_SHAKE_LEVEL && now - lastDiceSpike > 80) {

      lastDiceSpike = now;
      if (diceShakeCount == 0) {
        diceShakeStart = now;
      }
      diceShakeCount++;

      if (diceShakeCount >= DICE_SHAKES) {
        diceShakeCount = 0;
        if (screen == SCREEN_COIN) startCoinFlip();   // NEU 10.6
        else if (screen == SCREEN_SLOT) startSlotSpin();   // NEU 11.0
        else startDiceRoll();
      }
    }
    motionWindowStart = 0;
    return;
  }

  // Nur im Gesicht-Modus, nicht waehrend einer Reaktion oder kurz nach Tastendruck
  // NEU 11.4: und nicht im Schlaf (schlaeft = schlaeft)
  if (screen != SCREEN_FACE || reaction != REACT_NONE || now < imuIgnoreUntil || state == IDLE) {
    motionSpikes = 0;
    motionWindowStart = 0;
    return;
  }

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);

  float deviation = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);
  bool moving = deviation > MOTION_LEVEL;

  // NEU 11.3 (Fix): Jeder neue Ausschlag ueber TICKLE_LEVEL zaehlt. Nach 1,2 s
  // entscheidet die STAERKE: kraeftig = schwindelig, sanft = kichern,
  // einzelner kurzer Stoss aus der Ruhe = ueberrascht
  bool above = deviation > TICKLE_LEVEL;

  if (above && !tickleAbove) {

    if (motionWindowStart == 0) {
      motionWindowStart = now;
      motionSpikes = 0;
      maxDeviation = 0;
      // NEU 10.0: Lag der Stick vorher ruhig? (beim Tragen nicht)
      windowFromRest = (now - lastMotion) > REST_BEFORE_TAP;
      lastWindowMotion = now;
    }
    motionSpikes++;
  }
  tickleAbove = above;

  if (motionWindowStart != 0 && deviation > maxDeviation) {
    maxDeviation = deviation;
  }
  if (deviation > TAP_LEVEL) {
    lastSpike = now;
  }

  if (moving) {
    lastMotion = now;
    if (motionWindowStart != 0) {
      lastWindowMotion = now;
    }
  }

  // Auswertung nach 1,2 Sekunden
  if (motionWindowStart != 0 && now - motionWindowStart > 1200) {

    // NEU 10.0: Antippen nur, wenn er vorher ruhig lag UND danach
    // schnell wieder ruhig ist (kurzer Stoss statt Tragen/Hochheben)
    bool shortTap = windowFromRest && (lastWindowMotion - motionWindowStart) < 300;

    if (maxDeviation >= DIZZY_LEVEL && motionSpikes >= 3) {
      startReaction(REACT_DIZZY, 4000);           // kraeftig geschuettelt
    } else if (motionSpikes >= TICKLE_SHAKES && maxDeviation >= GIGGLE_MIN) {
      startReaction(REACT_GIGGLE, 2500);          // sanft geschuettelt = gekitzelt
    } else if (maxDeviation > TAP_LEVEL && shortTap) {
      startReaction(REACT_SURPRISED, 2500);
    }

    motionWindowStart = 0;
    motionSpikes = 0;
    maxDeviation = 0;
    imuIgnoreUntil = now + 800;
  }
}


// =================================
// NEU 11.7: METEORITENREGEN
// Kippen = Raumschiff links/rechts, Steinen ausweichen, Sterne sammeln
// =================================

const float METEOR_TILT_SPEED = 1.1f;   // wie stark Kippen das Raumschiff bewegt
const int METEOR_LIVES = 3;
const int METEOR_MAX = 12;
const int METEOR_BG = 18;
const int SHIP_Y = 121;

const Note SND_METEOR_HIT[]  = {{300, 70}, {220, 70}, {150, 180}};
const Note SND_METEOR_STAR[] = {{1600, 40}, {2200, 70}};
const Note SND_METEOR_OVER[] = {{600, 150}, {450, 150}, {300, 350}};

float meteorX[METEOR_MAX], meteorY[METEOR_MAX], meteorV[METEOR_MAX];
int meteorR[METEOR_MAX];
bool meteorIsStar[METEOR_MAX];
bool meteorOn[METEOR_MAX];
float bgStarX[METEOR_BG], bgStarY[METEOR_BG];

float shipX = 120, shipV = 0;
int meteorState = 0;           // 0 = Start, 1 = laeuft, 2 = vorbei
int meteorLives = METEOR_LIVES;
int meteorScore = 0;
int meteorBest = 0;
bool meteorNewBest = false;
uint32_t meteorStart = 0, nextMeteorFrame = 0, nextMeteorSpawn = 0, shipHitUntil = 0;

void startMeteor() {

  uint32_t now = millis();
  for (int i = 0; i < METEOR_MAX; i++) meteorOn[i] = false;
  for (int i = 0; i < METEOR_BG; i++) {
    bgStarX[i] = random(0, 240);
    bgStarY[i] = random(16, 135);
  }
  shipX = 120;
  shipV = 0;
  meteorLives = METEOR_LIVES;
  meteorScore = 0;
  meteorNewBest = false;
  meteorState = 1;
  meteorStart = now;
  nextMeteorSpawn = now + 600;
  shipHitUntil = 0;
  interact(3);
  PLAY(SND_CLICK);
}

void meteorGameOver() {

  meteorState = 2;
  if (meteorScore > meteorBest) {
    meteorBest = meteorScore;
    prefs.putInt("meteorbest", meteorBest);
    meteorNewBest = true;
    slotCheer = true;           // zurueck beim Gesicht freut sich BRO
    slotLedUntil = millis() + 2500;
    PLAY(SND_JACKPOT);
  } else {
    PLAY(SND_METEOR_OVER);
  }
}

void drawShip(int x) {

  canvas.fillTriangle(x - 10, SHIP_Y + 6, x - 16, SHIP_Y + 9, x - 10, SHIP_Y - 1, TFT_CYAN);   // Fluegel
  canvas.fillTriangle(x + 10, SHIP_Y + 6, x + 16, SHIP_Y + 9, x + 10, SHIP_Y - 1, TFT_CYAN);
  canvas.fillRoundRect(x - 10, SHIP_Y - 5, 20, 13, 5, TFT_CYAN);                                 // BRO-Kopf
  canvas.fillCircle(x - 4, SHIP_Y + 1, 2, TFT_BLACK);
  canvas.fillCircle(x + 4, SHIP_Y + 1, 2, TFT_BLACK);
  int f = random(3, 7);                                                                          // Flamme
  canvas.fillTriangle(x - 4, SHIP_Y + 8, x + 4, SHIP_Y + 8, x, SHIP_Y + 8 + f, TFT_ORANGE);
}

void drawHeart(int x, int y, uint16_t color) {

  canvas.fillCircle(x - 2, y, 2, color);
  canvas.fillCircle(x + 2, y, 2, color);
  canvas.fillTriangle(x - 4, y + 1, x + 4, y + 1, x, y + 5, color);
}

void drawMeteor() {

  canvas.fillSprite(TFT_BLACK);
  uint32_t now = millis();

  // Sterne im Hintergrund
  for (int i = 0; i < METEOR_BG; i++) {
    canvas.drawPixel((int)bgStarX[i], (int)bgStarY[i], (i % 3 == 0) ? TFT_WHITE : TFT_DARKGREY);
  }

  // Steine und Sterne
  for (int i = 0; i < METEOR_MAX; i++) {
    if (!meteorOn[i]) continue;
    int x = (int)meteorX[i], y = (int)meteorY[i], r = meteorR[i];
    if (meteorIsStar[i]) {
      drawStar(x, y, r + 2, r / 2 + 1, TFT_YELLOW);
    } else {
      canvas.fillTriangle(x - r / 2, y - r + 1, x + r / 2, y - r + 1, x, y - r * 2 - 2, TFT_ORANGE);   // Schweif
      canvas.fillCircle(x, y, r, 0x9A60);
      canvas.fillCircle(x - r / 3, y - r / 3, r / 3 + 1, 0x6180);                                      // Krater
      canvas.fillCircle(x + r / 3, y + r / 3, r / 4 + 1, 0x6180);
    }
  }

  // Raumschiff (blinkt nach einem Treffer)
  if (meteorState != 1 || now >= shipHitUntil || (now / 100) % 2) {
    drawShip((int)shipX);
  }

  drawHeader();

  char buf[24];
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE);
  snprintf(buf, sizeof(buf), "Punkte %d", meteorScore);
  canvas.drawString(buf, 5, 18);
  for (int i = 0; i < METEOR_LIVES; i++) {
    drawHeart(228 - i * 12, 20, i < meteorLives ? TFT_RED : 0x4208);
  }

  if (meteorState == 0) {

    canvas.setTextSize(2);
    canvas.setTextColor(TFT_CYAN);
    const char* t = "Kippen = fliegen";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 42);
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    t = "Steinen ausweichen, Sterne sammeln";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 66);
    snprintf(buf, sizeof(buf), "Rekord: %d", meteorBest);
    canvas.setTextColor(TFT_YELLOW);
    canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 80);
    canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_DARKGREEN);
    t = "M5 = Start";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 96);

  } else if (meteorState == 2) {

    canvas.setTextSize(3);
    canvas.setTextColor(TFT_RED);
    const char* t = "GAME OVER";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 38);
    canvas.setTextSize(2);
    if (meteorNewBest) {
      canvas.setTextColor((now / 200) % 2 ? TFT_YELLOW : TFT_ORANGE);
      t = "NEUER REKORD!";
      canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 68);
    } else {
      canvas.setTextColor(TFT_YELLOW);
      snprintf(buf, sizeof(buf), "Rekord: %d", meteorBest);
      canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 68);
    }
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_LIGHTGREY);
    t = "M5 = nochmal   M5 lang = zurueck";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 92);
  }

  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);
}

void updateMeteor() {

  uint32_t now = millis();
  if (now < nextMeteorFrame) return;
  nextMeteorFrame = now + 16;   // ca. 60 Bilder pro Sekunde

  if (meteorState != 1) {
    // Start- und Endbild: Sterne ziehen langsam weiter
    for (int i = 0; i < METEOR_BG; i++) {
      bgStarY[i] += 0.4f;
      if (bgStarY[i] > 135) { bgStarY[i] = 16; bgStarX[i] = random(0, 240); }
    }
    drawMeteor();
    return;
  }

  float el = (now - meteorStart) / 1000.0f;               // Sekunden seit Start
  float speed = 1.3f + el * 0.04f;                         // wird immer schneller
  if (speed > 4.5f) speed = 4.5f;
  int spawnEvery = 900 - (int)(el * 18);
  if (spawnEvery < 220) spawnEvery = 220;

  // Steuerung: wie im Labyrinth (quer)
  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float sx = ay;
  if (fabsf(sx) < 0.03f) sx = 0;
  shipV = (shipV + sx * METEOR_TILT_SPEED) * 0.88f;
  if (shipV > 6) shipV = 6;
  if (shipV < -6) shipV = -6;
  shipX += shipV;
  if (shipX < 14)  { shipX = 14;  shipV = 0; }
  if (shipX > 226) { shipX = 226; shipV = 0; }

  // neuen Stein oder Stern starten
  if (now >= nextMeteorSpawn) {
    nextMeteorSpawn = now + spawnEvery + random(0, 250);
    for (int i = 0; i < METEOR_MAX; i++) {
      if (meteorOn[i]) continue;
      meteorOn[i] = true;
      meteorIsStar[i] = random(0, 100) < 12;
      meteorR[i] = meteorIsStar[i] ? 5 : random(4, 10);
      meteorX[i] = random(10, 230);
      meteorY[i] = 10 - meteorR[i];
      meteorV[i] = speed * (0.8f + random(0, 50) / 100.0f);
      break;
    }
  }

  // bewegen + Zusammenstoss pruefen
  for (int i = 0; i < METEOR_MAX; i++) {
    if (!meteorOn[i]) continue;
    meteorY[i] += meteorV[i];
    int r = meteorR[i];

    if (fabsf(meteorX[i] - shipX) < r + 9 && fabsf(meteorY[i] - SHIP_Y) < r + 5) {
      meteorOn[i] = false;
      if (meteorIsStar[i]) {
        meteorScore += 5;
        PLAY(SND_METEOR_STAR);
      } else if (now >= shipHitUntil) {
        meteorLives--;
        shipHitUntil = now + 1500;
        slotLedUntil = now + 600;
        PLAY(SND_METEOR_HIT);
        if (meteorLives <= 0) {
          meteorGameOver();
          drawMeteor();
          return;
        }
      }
      continue;
    }

    if (meteorY[i] - r > 135) {
      meteorOn[i] = false;
      if (!meteorIsStar[i]) meteorScore++;   // ausgewichen
    }
  }

  for (int i = 0; i < METEOR_BG; i++) {
    bgStarY[i] += 0.5f + speed * 0.3f;
    if (bgStarY[i] > 135) { bgStarY[i] = 16; bgStarX[i] = random(0, 240); }
  }

  drawMeteor();
}


// =================================
// NEU 11.7: HEISSE KARTOFFEL
// BRO weitergeben, er tickt immer schneller - wer ihn beim BUMM hat, verliert
// =================================

const uint32_t POTATO_MIN_MS = 12000;    // kuerzeste Runde
const uint32_t POTATO_MAX_MS = 35000;    // laengste Runde

const Note SND_POTATO_TICK[] = {{1800, 25}};
const Note SND_POTATO_BOOM[] = {{180, 80}, {140, 80}, {110, 120}, {90, 200}, {70, 300}};

int potatoState = 0;           // 0 = bereit, 1 = laeuft, 2 = BUMM
int potatoRound = 0;
uint32_t potatoStart = 0, potatoFuse = 0, nextPotatoTick = 0, nextPotatoFrame = 0, potatoBoomAt = 0;

void startPotato() {

  uint32_t now = millis();
  potatoState = 1;
  potatoRound++;
  potatoStart = now;
  potatoFuse = random(POTATO_MIN_MS, POTATO_MAX_MS);
  nextPotatoTick = now + 300;
  interact(3);
  PLAY(SND_CLICK);
}

void potatoBoom() {

  potatoState = 2;
  potatoBoomAt = millis();
  slotLedUntil = potatoBoomAt + 2000;
  PLAY(SND_POTATO_BOOM);
}

// p = 0 (kalt) ... 1 (gleich BUMM)
void drawPotato(int cx, int cy, float p, bool burnt) {

  uint16_t col;
  if (burnt) {
    col = 0x3186;
  } else {
    int r = 200 + (int)(55 * p), g = 150 - (int)(80 * p), b = 80 - (int)(50 * p);
    col = canvas.color565(r, g, b);
  }
  canvas.fillEllipse(cx, cy, 46, 31, col);
  uint16_t spot = burnt ? 0x18C3 : canvas.color565(150, 100, 50);
  canvas.fillEllipse(cx - 30, cy - 12, 4, 3, spot);
  canvas.fillEllipse(cx + 28, cy + 14, 5, 3, spot);
  canvas.fillEllipse(cx + 34, cy - 8, 3, 2, spot);
  canvas.fillEllipse(cx - 22, cy + 18, 3, 2, spot);

  if (burnt) {
    // X-Augen
    for (int s = -1; s <= 1; s += 2) {
      int ex = cx + s * 14, ey = cy - 4;
      canvas.drawLine(ex - 5, ey - 5, ex + 5, ey + 5, TFT_WHITE);
      canvas.drawLine(ex - 5, ey + 5, ex + 5, ey - 5, TFT_WHITE);
      canvas.drawLine(ex - 4, ey - 5, ex + 6, ey + 5, TFT_WHITE);
      canvas.drawLine(ex - 4, ey + 5, ex + 6, ey - 5, TFT_WHITE);
    }
    canvas.drawLine(cx - 6, cy + 14, cx + 6, cy + 14, TFT_WHITE);
    return;
  }

  // Augen: je heisser, desto nervoeser
  int jx = (p > 0.6f) ? random(-1, 2) : 0;
  int jy = (p > 0.6f) ? random(-1, 2) : 0;
  int er = 8 + (int)(3 * p);
  for (int s = -1; s <= 1; s += 2) {
    int ex = cx + s * 14, ey = cy - 5;
    canvas.fillCircle(ex, ey, er, TFT_WHITE);
    canvas.fillCircle(ex + jx, ey + jy, 3, TFT_BLACK);
  }
  // Mund: ruhig -> zitternd
  if (p < 0.5f) {
    canvas.drawLine(cx - 6, cy + 13, cx + 6, cy + 13, TFT_BLACK);
  } else {
    for (int x = -8; x < 8; x += 4) {
      canvas.drawLine(cx + x, cy + 13, cx + x + 2, cy + 11, TFT_BLACK);
      canvas.drawLine(cx + x + 2, cy + 11, cx + x + 4, cy + 13, TFT_BLACK);
    }
  }
  // Schweisstropfen
  if (p > 0.45f) {
    int d = (millis() / 60) % 10;
    canvas.fillCircle(cx - 44, cy - 8 + d, 3, TFT_CYAN);
    canvas.fillTriangle(cx - 47, cy - 8 + d, cx - 41, cy - 8 + d, cx - 44, cy - 14 + d, TFT_CYAN);
    canvas.fillCircle(cx + 44, cy - 2 + (d + 5) % 10, 3, TFT_CYAN);
    canvas.fillTriangle(cx + 41, cy - 2 + (d + 5) % 10, cx + 47, cy - 2 + (d + 5) % 10, cx + 44, cy - 8 + (d + 5) % 10, TFT_CYAN);
  }
  // Dampf
  if (p > 0.7f) {
    int w = (millis() / 80) % 4;
    for (int i = -1; i <= 1; i++) {
      int x = cx + i * 14;
      canvas.drawLine(x, cy - 34, x + (w < 2 ? 3 : -3), cy - 40, TFT_LIGHTGREY);
      canvas.drawLine(x + (w < 2 ? 3 : -3), cy - 40, x, cy - 46, TFT_LIGHTGREY);
    }
  }
}

void drawPotatoScreen() {

  uint32_t now = millis();
  canvas.fillSprite(TFT_BLACK);

  char buf[28];
  const char* t;

  if (potatoState == 0) {

    drawPotato(120, 64, 0, false);
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    t = "Weitergeben oder sanft zuwerfen!";   // 11.9
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 104);
    canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_DARKGREEN);
    t = "M5 = Start";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 118);

  } else if (potatoState == 1) {

    float p = (float)(now - potatoStart) / potatoFuse;
    if (p > 1) p = 1;
    int shake = (p > 0.8f) ? random(-2, 3) : 0;
    drawPotato(120 + shake, 64, p, false);
    canvas.setTextSize(2);
    canvas.setTextColor(p > 0.7f ? TFT_RED : TFT_ORANGE);
    t = "Schnell weiter!";
    canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 108);

  } else {

    uint32_t since = now - potatoBoomAt;
    if (since < 1200) {
      // Explosion
      int r = 10 + since / 8;
      canvas.fillCircle(120, 70, r, TFT_RED);
      canvas.fillCircle(120, 70, r * 3 / 4, TFT_ORANGE);
      canvas.fillCircle(120, 70, r / 2, TFT_YELLOW);
      canvas.setTextSize(4);
      canvas.setTextColor(TFT_WHITE);
      t = "BUMM!";
      canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 55);
    } else {
      drawPotato(120, 58, 1, true);
      canvas.setTextSize(2);
      canvas.setTextColor(TFT_RED);
      t = "Verloren!";
      canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 96);
      canvas.setTextSize(1);
      canvas.setTextColor(TFT_LIGHTGREY);
      t = "Wer hatte ihn?   M5 = neue Runde";
      canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 120);
    }
  }

  drawHeader();
  if (potatoRound > 0) {
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_DARKGREY);
    snprintf(buf, sizeof(buf), "Runde %d", potatoRound);
    canvas.drawString(buf, 5, 18);
  }
  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);
}

void updatePotato() {

  uint32_t now = millis();

  if (potatoState == 1) {

    // 11.9: kein vorzeitiges BUMM mehr durch Bewegung - nur der Zeitzuender zaehlt
    if (now - potatoStart >= potatoFuse) {
      potatoBoom();
    } else if (now >= nextPotatoTick) {
      float p = (float)(now - potatoStart) / potatoFuse;
      PLAY(SND_POTATO_TICK);
      nextPotatoTick = now + 900 - (int)(780 * p);   // tickt immer schneller
    }
  }

  if (now >= nextPotatoFrame) {
    nextPotatoFrame = now + 40;
    drawPotatoScreen();
  }
}


// =================================
// NEU 11.8: ANGELN
// Schwung = auswerfen, stillhalten, beim Biss schnell hochreissen
// =================================

const float FISH_CAST_MIN = 1.2f;     // ab dieser Schwung-Staerke (g) wird ausgeworfen
const float FISH_CAST_MAX = 3.5f;     // so stark = ganz weit draussen
const float FISH_FIDGET = 0.35f;      // Zappeln beim Warten -> Fische hauen ab
const float FISH_EARLY = 1.2f;        // so stark ziehen vor dem Biss = zu frueh
const float FISH_STRIKE = 0.9f;       // so stark hochreissen beim Biss = Anhieb
const uint32_t FISH_BITE_MS = 1000;   // so viel Zeit hat man nach dem Biss
const int FISH_CASTS = 5;             // Wuerfe pro Runde
const int FISH_WATER_Y = 78;          // Wasseroberflaeche
const int ROD_X = 58, ROD_Y = 30;     // Spitze der Angel

const Note SND_FISH_CAST[]   = {{1400, 40}, {1100, 40}, {900, 40}, {700, 60}};
const Note SND_FISH_PLOP[]   = {{350, 40}, {250, 70}};
const Note SND_FISH_NIBBLE[] = {{900, 20}};
const Note SND_FISH_BITE[]   = {{1800, 60}, {0, 30}, {1800, 60}, {0, 30}, {1800, 90}};

struct FishType {
  const char* name;
  int minCm, maxCm;     // 0 = kein Fisch
  int points;
  uint16_t color;
  int nearW, farW;      // wie haeufig nah am Steg / weit draussen
};

const FishType FISHES[] = {
  {"Stint",          8, 14,  5, 0xC618, 40, 12},
  {"Barsch",        15, 30, 10, 0x6CE0, 30, 24},
  {"Forelle",       25, 45, 15, 0xBDF7, 18, 24},
  {"Hecht",         50, 90, 25, 0x4D04,  5, 18},
  {"Goldbarsch",    20, 35, 40, 0xFEA0,  2,  9},
  {"Alter Stiefel",  0,  0,  1, 0x8200,  5,  5},
  {"Schatzkiste!",   0,  0, 60, 0xA145,  0,  4},
};
const int FISH_TYPES = sizeof(FISHES) / sizeof(FishType);
const int FISH_BOOT = 5, FISH_CHEST = 6;

int fishState = 0;            // 0 Start, 1 auswerfen, 2 Pose fliegt, 3 warten, 4 BISS, 5 Ergebnis, 6 Runde vorbei
int fishCast = 0, fishScore = 0, fishBest = 0;
bool fishNewBest = false;
int fishCatch = -1, fishCm = 0, fishPoints = 0;   // fishCatch -1 = nichts gefangen
const char* fishMsg = "";
int fishBigCm = 0;            // groesster Fisch der Runde
uint32_t fishFastMs = 0;      // schnellste Reaktion der Runde
uint32_t fishReactMs = 0;
float fishDist = 0;           // 0 = nah ... 1 = ganz weit
float fishPeak = 0;
uint32_t fishT = 0, fishSwingAt = 0, fishBiteAt = 0, fishNibbleAt = 0, fishNibbleUntil = 0;
uint32_t fishScareUntil = 0, nextFishFrame = 0;
float shadowX[3], shadowV[3];

int fishBobberX() {
  return 78 + (int)(fishDist * 140);
}

void nextFishCast() {

  fishState = 1;
  fishT = millis();
  fishPeak = 0;
  fishSwingAt = 0;
  fishCatch = -1;
}

void startFishing() {

  fishCast = 0;
  fishScore = 0;
  fishNewBest = false;
  fishBigCm = 0;
  fishFastMs = 0;
  interact(3);
  PLAY(SND_CLICK);
  nextFishCast();
}

void fishLost(const char* msg) {

  fishCatch = -1;
  fishMsg = msg;
  fishState = 5;
  fishT = millis();
  fishCast++;
  PLAY(SND_SLOT_LOSE);
}

// welcher Fisch beisst? weiter draussen = seltenere Fische
int pickFish() {

  float w[FISH_TYPES];
  float sum = 0;
  for (int i = 0; i < FISH_TYPES; i++) {
    w[i] = FISHES[i].nearW + (FISHES[i].farW - FISHES[i].nearW) * fishDist;
    sum += w[i];
  }
  float r = random(0, 10000) / 10000.0f * sum;
  for (int i = 0; i < FISH_TYPES; i++) {
    if (r < w[i]) return i;
    r -= w[i];
  }
  return 0;
}

void fishCaught() {

  uint32_t now = millis();
  fishReactMs = now - fishT;
  fishCatch = pickFish();
  const FishType& f = FISHES[fishCatch];

  fishPoints = f.points;
  fishCm = 0;
  if (f.maxCm > 0) {
    fishCm = random(f.minCm, f.maxCm + 1);
    fishPoints += (fishCm - f.minCm) * f.points / (f.maxCm - f.minCm + 1) / 2;   // groesser = mehr Punkte
    if (fishReactMs < 400) fishPoints += 5;                                      // blitzschnell
    else if (fishReactMs < 600) fishPoints += 2;
    if (fishCm > fishBigCm) fishBigCm = fishCm;
  }
  if (fishFastMs == 0 || fishReactMs < fishFastMs) fishFastMs = fishReactMs;

  fishScore += fishPoints;
  fishCast++;
  fishState = 5;
  fishT = now;
  interact(3);

  if (fishCatch == FISH_CHEST || fishCatch == 4) {
    slotLedUntil = now + 2000;
    PLAY(SND_JACKPOT);
  } else if (fishCatch == FISH_BOOT) {
    PLAY(SND_POUT);
  } else {
    PLAY(SND_SLOT_WIN);
  }
}

void fishRoundOver() {

  fishState = 6;
  fishT = millis();
  if (fishScore > fishBest) {
    fishBest = fishScore;
    prefs.putInt("fishbest", fishBest);
    fishNewBest = true;
    slotCheer = true;           // zurueck beim Gesicht freut sich BRO
    slotLedUntil = millis() + 2500;
    PLAY(SND_JACKPOT);
  } else {
    PLAY(SND_DICE_DONE);
  }
}

// M5-Klick im Angel-Spiel
void fishButton() {

  uint32_t now = millis();
  if (fishState == 0 || (fishState == 6 && now - fishT > 800)) {
    startFishing();
  } else if (fishState == 5 && now - fishT > 600) {
    if (fishCast >= FISH_CASTS) fishRoundOver();
    else {
      PLAY(SND_CLICK);
      nextFishCast();
    }
  }
}

void drawFishShape(int cx, int cy, int len, uint16_t color, bool right) {

  int d = right ? 1 : -1;
  int h = len / 5 + 2;
  canvas.fillEllipse(cx, cy, len / 2, h, color);
  int tx = cx - d * (len / 2);
  canvas.fillTriangle(tx, cy, tx - d * (h + 3), cy - h - 1, tx - d * (h + 3), cy + h + 1, color);   // Schwanz
  canvas.fillCircle(cx + d * (len / 2 - 4), cy - 1, 1, TFT_BLACK);                                    // Auge
}

void drawBoot(int cx, int cy) {

  canvas.fillRect(cx - 4, cy - 12, 9, 16, 0x8200);
  canvas.fillRoundRect(cx - 4, cy + 1, 17, 7, 3, 0x8200);
  canvas.fillRect(cx - 4, cy + 7, 17, 2, 0x4100);
  canvas.drawLine(cx - 3, cy - 8, cx + 3, cy - 8, TFT_LIGHTGREY);
}

void drawChest(int cx, int cy) {

  canvas.fillRect(cx - 11, cy - 5, 22, 13, 0xA145);
  canvas.fillRoundRect(cx - 11, cy - 11, 22, 8, 3, 0x8200);
  canvas.fillRect(cx - 11, cy - 4, 22, 2, 0xFEA0);
  canvas.fillRect(cx - 2, cy - 5, 4, 5, 0xFEA0);
  if ((millis() / 200) % 2) drawStar(cx + 12, cy - 12, 4, 2, TFT_YELLOW);
}

void drawCatch(int idx, int cx, int cy) {

  if (idx == FISH_BOOT) {
    drawBoot(cx, cy);
  } else if (idx == FISH_CHEST) {
    drawChest(cx, cy);
  } else {
    int len = 14 + fishCm / 3;
    if (len > 40) len = 40;
    int wiggle = (millis() / 120) % 2 ? 1 : -1;
    drawFishShape(cx, cy + wiggle, len, FISHES[idx].color, (millis() / 300) % 2);
  }
}

// BRO auf dem Steg: mood 0 = normal, 1 = freut sich, 2 = traurig
void drawFisherBro(int mood) {

  canvas.fillRoundRect(13, 50, 24, 19, 6, TFT_CYAN);
  if (mood == 1) {
    canvas.drawLine(17, 59, 20, 56, TFT_BLACK); canvas.drawLine(20, 56, 23, 59, TFT_BLACK);   // ^ ^
    canvas.drawLine(27, 59, 30, 56, TFT_BLACK); canvas.drawLine(30, 56, 33, 59, TFT_BLACK);
  } else if (mood == 2) {
    canvas.drawLine(17, 58, 23, 58, TFT_BLACK);
    canvas.drawLine(27, 58, 33, 58, TFT_BLACK);
  } else {
    canvas.fillCircle(20, 58, 2, TFT_BLACK);
    canvas.fillCircle(30, 58, 2, TFT_BLACK);
  }
  // Angel
  canvas.drawLine(32, 62, ROD_X, ROD_Y, 0xC4A0);
  canvas.drawLine(33, 62, ROD_X + 1, ROD_Y, 0xC4A0);
}

void drawBobber(int x, int y) {

  canvas.drawLine(x, y - 4, x, y - 7, TFT_WHITE);
  canvas.fillCircle(x, y, 4, TFT_RED);
  canvas.fillRect(x - 4, y + 1, 9, 4, TFT_WHITE);
}

void drawCentered(const char* t, int y) {
  canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, y);
}

void drawFishScreen() {

  uint32_t now = millis();
  canvas.fillSprite(TFT_BLACK);
  char buf[32];
  const char* t;

  // Wasser mit Wellen
  uint16_t water = canvas.color565(0, 40, 100);
  canvas.fillRect(0, FISH_WATER_Y, 240, 135 - FISH_WATER_Y, water);
  for (int x = 0; x < 240; x += 2) {
    int w = (int)lroundf(sinf(x * 0.12f + now / 300.0f));
    canvas.drawPixel(x, FISH_WATER_Y + w, 0x5D7F);
  }

  // Fischschatten
  uint16_t shadow = canvas.color565(10, 70, 140);
  for (int i = 0; i < 3; i++) {
    canvas.fillEllipse((int)shadowX[i], 96 + i * 12, 9, 3, shadow);
  }

  // Steg
  canvas.fillRect(0, FISH_WATER_Y - 9, 46, 6, 0x8A22);
  canvas.fillRect(6, FISH_WATER_Y - 3, 4, 20, 0x6180);
  canvas.fillRect(34, FISH_WATER_Y - 3, 4, 20, 0x6180);

  int broMood = 0;
  if (fishState == 5) broMood = fishCatch >= 0 && fishCatch != FISH_BOOT ? 1 : 2;
  if (fishState == 6) broMood = 1;
  drawFisherBro(broMood);

  if (fishState == 1 || fishState == 0 || fishState == 6) {

    // Pose haengt an der Angel
    canvas.drawLine(ROD_X, ROD_Y, ROD_X, ROD_Y + 14, TFT_LIGHTGREY);
    drawBobber(ROD_X, ROD_Y + 18);

  } else if (fishState == 2) {

    // Pose fliegt im Bogen
    float p = (now - fishT) / 700.0f;
    if (p > 1) p = 1;
    int bx = ROD_X + (int)((fishBobberX() - ROD_X) * p);
    int by = ROD_Y + (int)((FISH_WATER_Y - ROD_Y) * p) - (int)(sinf(p * 3.1416f) * 28);
    canvas.drawLine(ROD_X, ROD_Y, bx, by, TFT_LIGHTGREY);
    drawBobber(bx, by);

  } else if (fishState == 3 || fishState == 4) {

    int bx = fishBobberX();
    int by = FISH_WATER_Y - 1 + (int)lroundf(sinf(now / 250.0f) * 1.5f);
    if (now < fishNibbleUntil) by += 3;              // falscher Zupfer
    if (fishState == 4) by = FISH_WATER_Y + 5;       // Pose geht unter
    canvas.drawLine(ROD_X, ROD_Y, bx, by - 5, TFT_LIGHTGREY);
    drawBobber(bx, by);
    canvas.fillRect(bx - 6, FISH_WATER_Y + 2, 13, 10, water);   // unter Wasser verdeckt

    if (fishState == 4) {
      int r = 6 + ((now - fishT) / 60) % 10;
      canvas.drawEllipse(bx, FISH_WATER_Y + 1, r, r / 3, TFT_WHITE);
      canvas.setTextSize(4);
      canvas.setTextColor(TFT_RED);
      int ex = bx - 10;
      if (ex > 210) ex = 210;
      canvas.drawString("!", ex + 2, 38);
      canvas.setTextSize(2);
      canvas.setTextColor((now / 100) % 2 ? TFT_YELLOW : TFT_ORANGE);
      canvas.drawString("BISS!", 72, 30);
    } else {
      // 11.9: Hinweis unten im Wasser, gut lesbar
      canvas.setTextSize(2);
      if (now < fishScareUntil) {
        canvas.setTextColor(TFT_ORANGE);
        drawCentered("Nicht zappeln!", 104);
      } else {
        canvas.setTextColor(TFT_WHITE);
        drawCentered("Pssst... warten", 104);
      }
    }

  } else if (fishState == 5) {

    if (fishCatch >= 0) {
      // Fang haengt an der Angel
      canvas.drawLine(ROD_X, ROD_Y, ROD_X + 12, ROD_Y + 12, TFT_LIGHTGREY);
      drawCatch(fishCatch, ROD_X + 14, ROD_Y + 24);

      canvas.setTextSize(2);
      canvas.setTextColor(fishCatch == 4 || fishCatch == FISH_CHEST ? 0xFEA0 : TFT_WHITE);
      int nx = 236 - canvas.textWidth(FISHES[fishCatch].name);
      canvas.drawString(FISHES[fishCatch].name, nx < 88 ? nx : 88, 26);
      canvas.setTextSize(1);
      canvas.setTextColor(TFT_WHITE);
      if (fishCm > 0) snprintf(buf, sizeof(buf), "%d cm   +%d Punkte", fishCm, fishPoints);
      else snprintf(buf, sizeof(buf), "+%d Punkte", fishPoints);
      canvas.drawString(buf, 88, 46);
      snprintf(buf, sizeof(buf), "Reaktion %d,%02d s", (int)(fishReactMs / 1000), (int)(fishReactMs % 1000) / 10);
      canvas.setTextColor(TFT_CYAN);
      canvas.drawString(buf, 88, 58);
    } else {
      canvas.setTextSize(2);
      canvas.setTextColor(0xFB2C);          // 11.9: helles Rot, unten im Wasser
      drawCentered(fishMsg, 102);
    }
    if (now - fishT > 600) {
      canvas.setTextSize(1);
      canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_WHITE);
      drawCentered(fishCast >= FISH_CASTS ? "M5 = Ergebnis" : "M5 = naechster Wurf", 123);
    }

  }

  // Start- und Endbild als Tafel
  if (fishState == 0 || fishState == 6) {
    canvas.fillRoundRect(70, 22, 164, 108, 8, TFT_BLACK);
    canvas.drawRoundRect(70, 22, 164, 108, 8, TFT_DARKGREY);
    canvas.setTextSize(1);
    int cx = 152;
    if (fishState == 0) {
      canvas.setTextColor(TFT_WHITE);
      t = "Schwung = auswerfen";
      canvas.drawString(t, cx - canvas.textWidth(t) / 2, 30);
      t = "Stillhalten...";
      canvas.drawString(t, cx - canvas.textWidth(t) / 2, 44);
      canvas.setTextColor(TFT_ORANGE);
      t = "BISS! = schnell hoch!";
      canvas.drawString(t, cx - canvas.textWidth(t) / 2, 58);
      canvas.setTextColor(TFT_LIGHTGREY);
      snprintf(buf, sizeof(buf), "%d Wuerfe pro Runde", FISH_CASTS);
      canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 74);
      canvas.setTextColor(TFT_YELLOW);
      snprintf(buf, sizeof(buf), "Rekord: %d", fishBest);
      canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 90);
      canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_DARKGREEN);
      t = "M5 = Start";
      canvas.drawString(t, cx - canvas.textWidth(t) / 2, 110);
    } else {
      canvas.setTextSize(2);
      canvas.setTextColor(TFT_WHITE);
      snprintf(buf, sizeof(buf), "%d Punkte", fishScore);
      canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 30);
      canvas.setTextSize(1);
      canvas.setTextColor(TFT_LIGHTGREY);
      if (fishBigCm > 0) {
        snprintf(buf, sizeof(buf), "Groesster Fisch: %d cm", fishBigCm);
        canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 54);
      }
      if (fishFastMs > 0) {
        snprintf(buf, sizeof(buf), "Schnellste: %d,%02d s", (int)(fishFastMs / 1000), (int)(fishFastMs % 1000) / 10);
        canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 66);
      }
      canvas.setTextSize(fishNewBest ? 2 : 1);
      if (fishNewBest) {
        canvas.setTextColor((now / 200) % 2 ? TFT_YELLOW : TFT_ORANGE);
        t = "NEUER REKORD!";
        canvas.drawString(t, cx - canvas.textWidth(t) / 2, 82);
      } else {
        canvas.setTextColor(TFT_YELLOW);
        snprintf(buf, sizeof(buf), "Rekord: %d", fishBest);
        canvas.drawString(buf, cx - canvas.textWidth(buf) / 2, 86);
      }
      canvas.setTextSize(1);
      canvas.setTextColor(TFT_LIGHTGREY);
      t = "M5 = nochmal";
      canvas.drawString(t, cx - canvas.textWidth(t) / 2, 110);
    }
  }

  drawHeader();

  if (fishState >= 1 && fishState <= 5) {
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE);
    int w = fishCast + (fishState == 5 ? 0 : 1);
    snprintf(buf, sizeof(buf), "Wurf %d/%d", w, FISH_CASTS);
    canvas.drawString(buf, 5, 18);
    snprintf(buf, sizeof(buf), "Punkte %d", fishScore);
    canvas.drawString(buf, 235 - canvas.textWidth(buf), 18);
  }

  if (fishState == 1) {
    canvas.setTextSize(1);
    canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_WHITE);
    t = "Schwung nach vorn";
    canvas.drawString(t, 150 - canvas.textWidth(t) / 2, 38);
    t = "= auswerfen!";
    canvas.drawString(t, 150 - canvas.textWidth(t) / 2, 50);
  }

  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);
}

void updateFish() {

  uint32_t now = millis();

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float dev = fabsf(sqrtf(ax * ax + ay * ay + az * az) - 1.0f);

  if (fishState == 1) {

    // auswerfen: staerkster Ausschlag des Schwungs zaehlt
    if (now - fishT > 600) {
      if (dev > FISH_CAST_MIN) {
        if (fishSwingAt == 0) fishSwingAt = now;
        if (dev > fishPeak) fishPeak = dev;
      }
      if (fishSwingAt && now - fishSwingAt > 200) {
        fishDist = (fishPeak - FISH_CAST_MIN) / (FISH_CAST_MAX - FISH_CAST_MIN);
        if (fishDist < 0) fishDist = 0;
        if (fishDist > 1) fishDist = 1;
        fishState = 2;
        fishT = now;
        PLAY(SND_FISH_CAST);
      }
    }

  } else if (fishState == 2) {

    if (now - fishT >= 700) {
      fishState = 3;
      fishT = now;
      PLAY(SND_FISH_PLOP);
      fishBiteAt = now + random(3000, 9000);
      fishNibbleAt = random(0, 100) < 60 ? now + random(1500, fishBiteAt - now - 700) : 0;
      fishNibbleUntil = 0;
      fishScareUntil = 0;
    }

  } else if (fishState == 3) {

    if (now - fishT > 1200) {   // erst nach dem Auswerfen ruhig werden
      if (dev > FISH_EARLY) {
        fishLost("Zu frueh gezogen!");
      } else if (dev > FISH_FIDGET) {
        if (now >= fishScareUntil) fishBiteAt += 1500;    // Fische erschrecken -> dauert laenger
        fishScareUntil = now + 1200;
      }
    }
    if (fishState == 3) {
      if (fishBiteAt < fishScareUntil + 500) fishBiteAt = fishScareUntil + 500;
      if (fishNibbleAt && now >= fishNibbleAt) {
        fishNibbleAt = 0;
        fishNibbleUntil = now + 250;
        PLAY(SND_FISH_NIBBLE);
      }
      if (now >= fishBiteAt) {
        fishState = 4;
        fishT = now;
        slotLedUntil = now + FISH_BITE_MS;
        PLAY(SND_FISH_BITE);
      }
    }

  } else if (fishState == 4) {

    if (dev > FISH_STRIKE) {
      slotLedUntil = 0;
      fishCaught();
    } else if (now - fishT > FISH_BITE_MS) {
      fishLost("Zu langsam! Weg!");
    }
  }

  if (now >= nextFishFrame) {
    nextFishFrame = now + 30;
    // Fischschatten schwimmen (erschreckt = schnell weg)
    for (int i = 0; i < 3; i++) {
      float v = (now < fishScareUntil) ? shadowV[i] * 4 : shadowV[i];
      shadowX[i] += v;
      if (shadowX[i] < 50 || shadowX[i] > 235) {
        shadowV[i] = -shadowV[i];
        shadowX[i] = shadowX[i] < 50 ? 50 : 235;
      }
    }
    drawFishScreen();
  }
}


// =================================
// NEU 12.0: HELFER - WASSERWAAGE
// flach hinlegen = runde Libelle, auf die lange Kante stellen = Roehrenlibelle
// =================================

const float LEVEL_OK = 0.5f;   // so genau (Grad) = gerade (gruen)

float lvlX = 0, lvlY = 0, lvlZ = 1;             // geglaettete Messwerte (x = rechts, y = unten)
float lvlOffX = 0, lvlOffY = 0, lvlOffR = 0;    // Nullpunkt (M5 = nullen)
int lvlMode = 0;                                // 0 = flach, 1 = lange Kante, 2 = kurze Kante
float lvlA = 0, lvlB = 0;                       // gemessene Winkel
bool lvlWasOk = false;
uint32_t nextLevelFrame = 0;

void drawDegValue(float v, int x, int y, int size, uint16_t col) {

  char buf[12];
  snprintf(buf, sizeof(buf), "%.1f", fabsf(v) < 0.05f ? 0.0f : v);
  canvas.setTextSize(size);
  canvas.setTextColor(col);
  canvas.drawString(buf, x, y);
  int w = canvas.textWidth(buf);
  canvas.drawCircle(x + w + size + 1, y + size + 1, size, col);   // Grad-Zeichen
}

void levelZero() {

  if (lvlMode == 0) {
    lvlOffX += lvlA;
    lvlOffY += lvlB;
    prefs.putFloat("lvlox", lvlOffX);
    prefs.putFloat("lvloy", lvlOffY);
  } else {
    lvlOffR += lvlA;
    prefs.putFloat("lvlor", lvlOffR);
  }
  showToast("Nullpunkt gesetzt");
  PLAY(SND_CLICK);
}

void levelReset() {

  lvlOffX = lvlOffY = lvlOffR = 0;
  prefs.putFloat("lvlox", 0);
  prefs.putFloat("lvloy", 0);
  prefs.putFloat("lvlor", 0);
  showToast("Nullpunkt geloescht");
  PLAY(SND_CLICK);
}

void drawLevelScreen() {

  canvas.fillSprite(TFT_BLACK);
  const float RAD = 57.2958f;

  bool ok;
  uint16_t bubbleCol;

  if (lvlMode == 0) {

    // flach: runde Libelle
    lvlA = atan2f(lvlX, fabsf(lvlZ)) * RAD - lvlOffX;
    lvlB = atan2f(lvlY, fabsf(lvlZ)) * RAD - lvlOffY;
    ok = fabsf(lvlA) < LEVEL_OK && fabsf(lvlB) < LEVEL_OK;
    bubbleCol = ok ? TFT_GREEN : TFT_YELLOW;

    int cx = 64, cy = 70, r = 48;
    canvas.fillCircle(cx, cy, r, canvas.color565(20, 60, 20));
    canvas.drawCircle(cx, cy, r, TFT_LIGHTGREY);
    canvas.drawCircle(cx, cy, 11, TFT_LIGHTGREY);
    canvas.drawLine(cx - r, cy, cx + r, cy, TFT_DARKGREY);
    canvas.drawLine(cx, cy - r, cx, cy + r, TFT_DARKGREY);
    float bx = -lvlA * 5, by = -lvlB * 5;          // Blase wandert zur hohen Seite
    float d = sqrtf(bx * bx + by * by);
    if (d > r - 9) { bx *= (r - 9) / d; by *= (r - 9) / d; }
    canvas.fillCircle(cx + (int)bx, cy + (int)by, 8, bubbleCol);
    canvas.fillCircle(cx + (int)bx - 3, cy + (int)by - 3, 2, TFT_WHITE);

    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.setTextSize(1);
    canvas.drawString("links/rechts", 134, 26);
    canvas.drawString("vorn/hinten", 134, 64);
    drawDegValue(lvlA, 134, 38, 2, fabsf(lvlA) < LEVEL_OK ? TFT_GREEN : TFT_WHITE);
    drawDegValue(lvlB, 134, 76, 2, fabsf(lvlB) < LEVEL_OK ? TFT_GREEN : TFT_WHITE);

  } else {

    // auf der Kante: Roehrenlibelle
    if (lvlMode == 1) lvlA = atan2f(lvlX, fabsf(lvlY)) * RAD - lvlOffR;
    else              lvlA = atan2f(lvlY, fabsf(lvlX)) * RAD - lvlOffR;
    ok = fabsf(lvlA) < LEVEL_OK;
    bubbleCol = ok ? TFT_GREEN : TFT_YELLOW;

    int tx = 20, tw = 200, ty = 40, th = 26;
    canvas.fillRoundRect(tx, ty, tw, th, 13, canvas.color565(20, 60, 20));
    canvas.drawRoundRect(tx, ty, tw, th, 13, TFT_LIGHTGREY);
    canvas.drawLine(120 - 16, ty, 120 - 16, ty + th - 1, TFT_LIGHTGREY);
    canvas.drawLine(120 + 16, ty, 120 + 16, ty + th - 1, TFT_LIGHTGREY);
    float bx = -lvlA * 9;
    if (lvlMode == 2 && lvlX < 0) bx = -bx;
    if (bx > 82) bx = 82;
    if (bx < -82) bx = -82;
    canvas.fillRoundRect(120 + (int)bx - 14, ty + 5, 28, th - 10, 8, bubbleCol);
    canvas.fillRect(120 + (int)bx - 8, ty + 7, 8, 2, TFT_WHITE);

    char buf[12];
    snprintf(buf, sizeof(buf), "%.1f", fabsf(lvlA) < 0.05f ? 0.0f : fabsf(lvlA));
    canvas.setTextSize(3);
    int w = canvas.textWidth(buf);
    drawDegValue(fabsf(lvlA), 120 - w / 2 - 4, 76, 3, ok ? TFT_GREEN : TFT_WHITE);
  }

  if (ok) {
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_GREEN);
    if (lvlMode == 0) canvas.drawString("GERADE!", 134, 98);
    else drawCentered("GERADE!", 104);
  }
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY);
  drawCentered("M5 = nullen   B = Nullpunkt weg", 125);

  drawHeader();
  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);

  // kurzer Piep, wenn es gerade wird (erst wieder, wenn es deutlich schief war)
  if (ok && !lvlWasOk) {
    lvlWasOk = true;
    PLAY(SND_COIN);
  } else if (fabsf(lvlA) > 2 * LEVEL_OK || (lvlMode == 0 && fabsf(lvlB) > 2 * LEVEL_OK)) {
    lvlWasOk = false;
  }
}

void updateLevel() {

  uint32_t now = millis();
  if (now < nextLevelFrame) return;
  nextLevelFrame = now + 30;

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  lvlX += (ay - lvlX) * 0.15f;   // wie im Labyrinth: x = ay, y = ax
  lvlY += (ax - lvlY) * 0.15f;
  lvlZ += (az - lvlZ) * 0.15f;

  // Lage erkennen (mit etwas Abstand, damit es nicht hin und her springt)
  float fx = fabsf(lvlX), fy = fabsf(lvlY), fz = fabsf(lvlZ);
  if (fz > 0.8f) lvlMode = 0;
  else if (fy > 0.8f) lvlMode = 1;
  else if (fx > 0.8f) lvlMode = 2;

  drawLevelScreen();
}


// =================================
// NEU 12.0: HELFER - ZAEHNEPUTZEN
// 2 Minuten, 4 Bereiche je 30 Sekunden, am Ende gibt es einen Stern
// =================================

const uint32_t BRUSH_MS = 120000;
const uint32_t BRUSH_PART_MS = BRUSH_MS / 4;
const char* BRUSH_PARTS[] = {"Oben links", "Oben rechts", "Unten rechts", "Unten links"};
const char* BRUSH_CHEERS[] = {"Super!", "Weiter so!", "Fast fertig!"};

int brushState = 0;             // 0 = bereit, 1 = putzt, 2 = Pause, 3 = fertig
uint32_t brushStart = 0, brushBefore = 0, brushDoneAt = 0, brushCheerUntil = 0, nextBrushFrame = 0;
int brushPart = 0, brushStars = 0;

uint32_t brushElapsed() {
  uint32_t e = brushBefore + (brushState == 1 ? millis() - brushStart : 0);
  return e > BRUSH_MS ? BRUSH_MS : e;
}

void brushButton() {

  uint32_t now = millis();
  if (brushState == 0 || (brushState == 3 && now - brushDoneAt > 1500)) {
    brushState = 1;
    brushBefore = 0;
    brushStart = now;
    brushPart = 0;
    brushCheerUntil = 0;
    interact(3);
    PLAY(SND_START);
  } else if (brushState == 1) {
    brushBefore = brushElapsed();
    brushState = 2;
    PLAY(SND_CLICK);
  } else if (brushState == 2) {
    brushStart = now;
    brushState = 1;
    PLAY(SND_CLICK);
  }
}

// Mund: 0 oben links, 1 oben rechts, 2 unten rechts, 3 unten links
void drawMouth(int active, bool running) {

  uint32_t now = millis();
  canvas.fillRoundRect(10, 26, 98, 72, 24, canvas.color565(120, 30, 50));   // Mund
  canvas.drawRoundRect(10, 26, 98, 72, 24, canvas.color565(230, 110, 130));
  for (int row = 0; row < 2; row++) {
    for (int i = 0; i < 6; i++) {
      int part = row == 0 ? (i < 3 ? 0 : 1) : (i < 3 ? 3 : 2);
      uint16_t col = TFT_WHITE;
      if (brushState == 3 || part < active) col = TFT_GREEN;                       // schon sauber
      else if (part == active && brushState != 0) col = (now / 300) % 2 ? TFT_CYAN : TFT_WHITE;
      int x = 20 + i * 13;
      int y = row == 0 ? 36 : 74;
      canvas.fillRoundRect(x, y, 11, 14, 3, col);
    }
  }
  if (running && active >= 0 && active < 4) {
    // Zahnbuerste schrubbt hin und her
    int bx = (active == 0 || active == 3) ? 40 : 78;
    bx += (int)(sinf(now / 60.0f) * 6);
    int by = (active <= 1) ? 54 : 66;
    canvas.fillRect(bx - 12, by - 3, 24, 6, TFT_SKYBLUE);
    for (int k = 0; k < 5; k++) {   // Borsten zu den Zaehnen hin
      int x = bx - 10 + k * 5;
      if (active <= 1) canvas.drawLine(x, by - 4, x, by - 8, TFT_WHITE);
      else             canvas.drawLine(x, by + 3, x, by + 7, TFT_WHITE);
    }
    canvas.fillRect(bx + 12, by - 2, 26, 4, TFT_SKYBLUE);   // Griff
  }
}

void drawBrushScreen() {

  uint32_t now = millis();
  canvas.fillSprite(TFT_BLACK);
  char buf[24];
  const char* t;

  uint32_t e = brushElapsed();
  int part = brushState == 3 ? 4 : (int)(e / BRUSH_PART_MS);
  if (part > 3 && brushState != 3) part = 3;

  if (brushState == 3) {

    float s = 1.0f + 0.15f * sinf(now / 150.0f);
    drawStar(60, 64, (int)(32 * s), (int)(14 * s), TFT_YELLOW);
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_GREEN);
    canvas.drawString("Super", 124, 34);
    canvas.drawString("geputzt!", 124, 54);
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_YELLOW);
    snprintf(buf, sizeof(buf), "+1 Stern  (%d)", brushStars);
    canvas.drawString(buf, 124, 80);
    canvas.setTextColor(TFT_LIGHTGREY);
    canvas.drawString("M5 = nochmal", 124, 100);

  } else {

    drawMouth(brushState == 0 ? -1 : part, brushState == 1);

    // Restzeit
    uint32_t left = (BRUSH_MS - e + 999) / 1000;
    snprintf(buf, sizeof(buf), "%d:%02d", (int)(left / 60), (int)(left % 60));
    canvas.setTextSize(4);
    canvas.setTextColor(brushState == 2 ? TFT_DARKGREY : TFT_WHITE);
    canvas.drawString(buf, 174 - canvas.textWidth(buf) / 2, 30);

    canvas.setTextSize(1);
    canvas.setTextColor(TFT_YELLOW);
    snprintf(buf, sizeof(buf), "Sterne: %d", brushStars);
    drawStar(132, 77, 5, 2, TFT_YELLOW);
    canvas.drawString(buf, 142, 74);
    canvas.setTextColor((now / 400) % 2 ? TFT_GREEN : TFT_DARKGREEN);
    t = brushState == 0 ? "M5 = Start" : brushState == 1 ? "M5 = Pause" : "M5 = weiter";
    canvas.drawString(t, 174 - canvas.textWidth(t) / 2, 90);

    // Bereich oder Lob
    canvas.setTextSize(2);
    if (brushState == 0) {
      canvas.setTextColor(TFT_CYAN);
      t = "Zaehne putzen!";
    } else if (now < brushCheerUntil) {
      canvas.setTextColor(TFT_GREEN);
      t = BRUSH_CHEERS[(part - 1) % 3];
    } else if (brushState == 2) {
      canvas.setTextColor(TFT_DARKGREY);
      t = "Pause";
    } else {
      canvas.setTextColor(TFT_CYAN);
      t = BRUSH_PARTS[part];
    }
    drawCentered(t, 104);

    // Fortschritt
    canvas.drawRect(10, 124, 220, 8, TFT_DARKGREY);
    canvas.fillRect(11, 125, (int)(218.0f * e / BRUSH_MS), 6, TFT_GREEN);
    for (int k = 1; k < 4; k++) canvas.drawLine(10 + k * 55, 122, 10 + k * 55, 133, TFT_LIGHTGREY);
  }

  drawHeader();
  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);
}

void updateBrush() {

  uint32_t now = millis();

  if (brushState == 1) {
    uint32_t e = brushElapsed();
    if (e >= BRUSH_MS) {
      brushState = 3;
      brushDoneAt = now;
      brushStars++;
      prefs.putInt("brushstars", brushStars);
      slotLedUntil = now + 2500;
      slotCheer = true;            // zurueck beim Gesicht freut sich BRO
      PLAY(SND_JACKPOT);
    } else {
      int part = e / BRUSH_PART_MS;
      if (part != brushPart) {     // naechster Bereich
        brushPart = part;
        brushCheerUntil = now + 2000;
        PLAY(SND_SLOT_PAIR);
      }
    }
  }

  if (now >= nextBrushFrame) {
    nextBrushFrame = now + 40;
    drawBrushScreen();
  }
}


// =================================
// NEU 12.0: HELFER - TRINK-ERINNERUNG
// alle 45 Minuten (wenn BRO wach ist): "Schluck Wasser?  B = Ja"
// =================================

const uint32_t DRINK_EVERY = 45UL * 60 * 1000;   // so oft erinnern
const uint32_t DRINK_AGAIN = 10UL * 60 * 1000;   // nicht reagiert -> nach 10 min nochmal
const uint32_t DRINK_ASK_MS = 60000;             // so lange steht die Frage da

// drinkWanted, drinkAsking stehen oben beim Menue
uint32_t nextDrink = 0, drinkAskUntil = 0;
int drinkCount = 0, drinkDay = -1;

void updateDrink() {

  uint32_t now = millis();
  if (!drinkWanted) {
    drinkAsking = false;
    return;
  }

  if (drinkAsking) {
    if (now > drinkAskUntil || state == IDLE) {
      drinkAsking = false;
      nextDrink = now + DRINK_AGAIN;
    }
    return;
  }

  if (now >= nextDrink) {
    if (screen == SCREEN_FACE && state != IDLE && reaction == REACT_NONE && act == ACT_NONE) {
      drinkAsking = true;
      drinkAskUntil = now + DRINK_ASK_MS;
      slotLedUntil = now + 1500;
      PLAY(SND_ASK);
    } else {
      nextDrink = now + 60000;     // gerade unpassend -> in 1 min nochmal schauen
    }
  }
}

void drinkDone() {

  struct tm t;
  if (getLocalTime(&t, 0) && t.tm_year >= (2024 - 1900)) {
    if (t.tm_yday != drinkDay) {   // neuer Tag -> neu zaehlen
      drinkDay = t.tm_yday;
      drinkCount = 0;
    }
  }
  drinkCount++;
  drinkAsking = false;
  nextDrink = millis() + DRINK_EVERY;
  static char txt[28];
  snprintf(txt, sizeof(txt), "Prost! Glas Nr. %d :)", drinkCount);
  say(txt, 2500);
  interact(5);
  PLAY(SND_HAPPY);
}


// =================================
// NEU 10.2: MENUE-AKTIONEN
// =================================

void toggleDesktopMode() {

  desktopMode = !desktopMode;
  prefs.putBool("desktop", desktopMode);
  soloSleep = false;   // NEU 11.3
  reaction = REACT_NONE;

  if (desktopMode) {
    // wieder das tun, was der PC zuletzt wollte (PC aus -> schlafen)
    setState(isPcOnline() ? pcState : IDLE);
  } else {
    setState(ACTIVE);  // Augen auf
  }
}

void menuSelect() {

  switch (menuItem(menuIndex)) {   // 11.2: Eintrag statt Platz

    case 0:  // Wuerfeln
      screen = SCREEN_DICE;
      diceRolled = false;
      diceRolling = false;
      PLAY(SND_CLICK);
      break;

    case 12:  // NEU 11.7: Meteoritenregen
      screen = SCREEN_METEOR;
      meteorState = 0;
      meteorScore = 0;
      meteorLives = METEOR_LIVES;
      for (int i = 0; i < METEOR_MAX; i++) meteorOn[i] = false;
      for (int i = 0; i < METEOR_BG; i++) {
        bgStarX[i] = random(0, 240);
        bgStarY[i] = random(16, 135);
      }
      shipX = 120;
      PLAY(SND_CLICK);
      break;

    case 13:  // NEU 11.7: Heisse Kartoffel
      screen = SCREEN_POTATO;
      potatoState = 0;
      potatoRound = 0;
      PLAY(SND_CLICK);
      break;

    case 14:  // NEU 11.8: Angeln
      screen = SCREEN_FISH;
      fishState = 0;
      for (int i = 0; i < 3; i++) {
        shadowX[i] = random(60, 230);
        shadowV[i] = (random(0, 2) ? 1 : -1) * (0.3f + random(0, 40) / 100.0f);
      }
      PLAY(SND_CLICK);
      break;

    case 2:  // NEU 11.0: Automat
      screen = SCREEN_SLOT;
      slotSpinning = false;
      slotResult = -2;
      PLAY(SND_CLICK);
      break;

    case 3:  // NEU 10.4: Labyrinth (11.0: Platz 4)
      screen = SCREEN_MAZE;
      startBoard(0);
      PLAY(SND_CLICK);
      break;

    case 1:  // NEU 10.6: Muenzwurf (10.9: Platz 2)
      screen = SCREEN_COIN;
      coinFlipping = false;
      coinFlipped = false;
      kopfCount = 0;
      zahlCount = 0;
      PLAY(SND_CLICK);
      break;

    case 4:  // Desktop-Modus
      toggleDesktopMode();
      PLAY(SND_CLICK);
      break;

    case 5:  // Ton
      soundOn = !soundOn;
      if (soundOn) playSound(SND_SOUND_ON, 2, true);
      break;

    case 6:  // NEU 10.7: Mikro
      micWanted = !micWanted;
      prefs.putBool("mic", micWanted);
      PLAY(SND_CLICK);
      break;

    case 7:  // Zurueck
      screen = SCREEN_FACE;
      PLAY(SND_CLICK);
      break;

    case 8:  // NEU 11.2: Einstellungen oeffnen
      menuLevel = 1;
      menuIndex = 0;
      PLAY(SND_CLICK);
      break;

    case 22:  // NEU 13.0: Verbindung anzeigen
      screen = SCREEN_NETINFO;
      PLAY(SND_CLICK);
      break;

    case 23:  // NEU 13.0: Entkoppeln (zweimal druecken)
      if (!pairedToken.length()) {
        showToast("Nicht gekoppelt");
      } else if (confirmItem == 23 && millis() < confirmUntil) {
        unpair();
        confirmItem = -1;
        showToast("Entkoppelt");
      } else {
        confirmItem = 23;
        confirmUntil = millis() + 3000;
      }
      PLAY(SND_CLICK);
      break;

    case 24:  // NEU 13.0: WLAN neu einrichten (zweimal druecken)
      if (confirmItem == 24 && millis() < confirmUntil) {
        showToast("Neustart...");
        drawFace();
        resetWifi();
      } else {
        confirmItem = 24;
        confirmUntil = millis() + 3000;
      }
      PLAY(SND_CLICK);
      break;

    case 9:  // NEU 11.2: Nachtruhe
      quietWanted = !quietWanted;
      prefs.putBool("quiet", quietWanted);
      PLAY(SND_CLICK);
      break;

    case 11:  // NEU 11.5: Ausrichtung quer/hochkant
      portraitWanted = !portraitWanted;
      prefs.putBool("portrait", portraitWanted);
      if (portraitWanted && !portraitOk) showToast("Zu wenig Speicher");
      else showToast(portraitWanted ? "Gesicht, Uhr, Wetter hochkant" : "Alles quer");
      PLAY(SND_CLICK);
      break;

    case 10:  // NEU 11.2: zurueck zum Hauptmenue (12.0: auch aus Spiele und Helfer)
    case 17:
    case 21:
      menuBackToMain();
      PLAY(SND_CLICK);
      break;

    case 15:  // NEU 12.0: Untermenue Spiele
      menuLevel = 2;
      menuIndex = 0;
      PLAY(SND_CLICK);
      break;

    case 16:  // NEU 12.0: Untermenue Helfer
      menuLevel = 3;
      menuIndex = 0;
      PLAY(SND_CLICK);
      break;

    case 18:  // NEU 12.0: Wasserwaage
      screen = SCREEN_LEVEL;
      lvlWasOk = false;
      PLAY(SND_CLICK);
      break;

    case 19:  // NEU 12.0: Zaehneputzen
      screen = SCREEN_BRUSH;
      brushState = 0;
      PLAY(SND_CLICK);
      break;

    case 20:  // NEU 12.0: Trink-Erinnerung
      drinkWanted = !drinkWanted;
      prefs.putBool("drink", drinkWanted);
      drinkAsking = false;
      nextDrink = millis() + DRINK_EVERY;
      showToast(drinkWanted ? "Alle 45 Min. trinken" : "Trink-Erinnerung aus");
      PLAY(SND_CLICK);
      break;
  }

  drawFace();
}


// =================================
// NEU 10.7: MIKROFON
// Mikrofon und Lautsprecher teilen sich beim Plus2 einen Kanal:
// Mikro hoert nur im Gesicht-Modus zu, solange kein Ton laeuft.
// =================================

void analyzeMic() {

  if (micWarmup > 0) {   // die ersten Messungen nach dem Einschalten ignorieren
    micWarmup--;
    return;
  }

  const int n = sizeof(micBuf) / sizeof(micBuf[0]);
  long sum = 0;
  for (int i = 0; i < n; i++) sum += micBuf[i];
  int mean = sum / n;

  int peak = 0;
  long acc = 0;
  for (int i = 0; i < n; i++) {
    int v = abs(micBuf[i] - mean);
    if (v > peak) peak = v;
    acc += v;
  }
  int avg = acc / n;

  uint32_t now = millis();

  // Klatschen: kurzer, sehr lauter Knall, waehrend es sonst nicht dauernd laut ist
  if (peak > CLAP_LEVEL && micFloor < LOUD_LEVEL && now - lastClapAt > 120) {
    lastClapAt = now;
    if (clapCount == 0) firstClapAt = now;
    clapCount++;
  } else {
    micFloor = micFloor * 0.97f + avg * 0.03f;  // Hintergrund-Lautstaerke
  }

  // NEU 11.3: Geraeusch merken (haelt ihn wach) und Musik erkennen
  if (avg > MUSIC_LEVEL * 7 / 10) lastNoiseAt = now;

  if (musicWindowStart == 0) musicWindowStart = now;
  musicFrames++;
  if (avg > MUSIC_LEVEL) musicLoudFrames++;

  // Takt: Lautstaerke springt deutlich ueber den gleitenden Durchschnitt
  if (avg > MUSIC_LEVEL && avg > musicSlow * 1.4f && now - lastBeatAt > 250) {
    lastBeatAt = now;
    beatCount++;
    if (musicPlaying()) beatSide = -beatSide;
  }
  musicSlow = musicSlow * 0.95f + avg * 0.05f;

  if (now - musicWindowStart >= 4000) {
    bool continuous = musicLoudFrames * 10 >= musicFrames * 8;   // 80 % der Zeit Ton (Sprechen hat mehr Pausen)
    if (continuous && beatCount >= MUSIC_BEATS_MIN && beatCount <= 20) {
      if (!musicPlaying() && reaction == REACT_NONE && state != IDLE) say("Oh, Musik! :)", 2000);
      musicUntil = now + 5000;
    } else if (musicLoudFrames * 10 < musicFrames * 3) {
      musicUntil = 0;   // still -> aufhoeren
    }
    musicWindowStart = now;
    musicFrames = 0;
    musicLoudFrames = 0;
    beatCount = 0;
  }

  // Dauerhaft laut?
  if (avg > LOUD_LEVEL && state != IDLE) {   // 11.4: im Schlaf nicht "Zu laut!"
    if (loudSince == 0) loudSince = now;
    if (now - loudSince > LOUD_TIME) {
      if (reaction == REACT_NONE || reaction == REACT_LOUD) {
        if (reaction == REACT_NONE) say("Zu laut!", 2000);   // NEU 10.8
        reaction = REACT_LOUD;              // Augen zukneifen, solange es laut ist
        reactionUntil = now + 1500;
        drawFace();
      }
    }
  } else {
    loudSince = 0;
  }
}

void updateClaps() {

  if (clapCount == 0 || millis() - firstClapAt < 700) {
    return;
  }

  int count = clapCount;
  clapCount = 0;

  // 10.9: Tastenklick ist kein Klatschen
  if (millis() - lastInteraction < 1000 || M5.BtnA.isPressed() || M5.BtnB.isPressed()) {
    return;
  }

  if (reaction != REACT_NONE || state == IDLE) {   // 11.4: im Schlaf kein Klatschen
    return;
  }

  lastNoiseAt = millis();   // NEU 11.3: Klatschen haelt ihn wach

  if (count >= 2) {
    startReaction(REACT_HAPPY, 3000);       // 2x klatschen: freut sich
    interact(2);
  } else {
    startReaction(REACT_SURPRISED, 2000);   // 1x klatschen: ueberrascht
  }
}

// schaltet zwischen Mikro und Lautsprecher um
void updateAudio() {

  uint32_t now = millis();

  bool soundBusy = soundPos < soundLength || (!micOn && M5.Speaker.isPlaying());
  if (soundBusy) lastSoundEnd = now;

  bool want = micWanted && screen == SCREEN_FACE && !soundBusy && now - lastSoundEnd > 400;

  if (want && !micOn) {
    M5.Speaker.end();
    M5.Mic.begin();
    micOn = true;
    micStarted = false;
    micWarmup = 4;
    clapCount = 0;
    loudSince = 0;
  }

  if (!want && micOn) {
    uint32_t waitStart = millis();
    while (M5.Mic.isRecording() && millis() - waitStart < 100) delay(1);
    M5.Mic.end();
    M5.Speaker.begin();
    M5.Speaker.setVolume(160);
    micOn = false;
    micStarted = false;
    clapCount = 0;
  }

  if (micOn && (!micStarted || !M5.Mic.isRecording())) {
    if (micStarted) analyzeMic();
    M5.Mic.record(micBuf, sizeof(micBuf) / sizeof(micBuf[0]), 16000);
    micStarted = true;
  }

  if (micOn) {
    updateClaps();
  }
}


// =================================
// NEU 13.0: NETZ - WLAN-EINRICHTUNG AM HANDY, NAME IM NETZ, KOPPELN, UPDATES UEBERS WLAN
// =================================
// Ohne gespeichertes WLAN macht BRO ein eigenes WLAN "BRO-AI-Setup" auf.
// Handy damit verbinden (QR-Code auf dem Display), Seite oeffnet sich, WLAN + Passwort + Stadt eingeben.
// Danach ist BRO im Heimnetz z. B. unter http://bro-ai-3f2a.local erreichbar (Name steht im Menue
// Einstellungen > Verbindung). BRO AI Connect findet und koppelt ihn (Ja = M5, Nein = B).
// Die alten Befehle (/active, /look, /sleep ...) gehen weiterhin, z. B. fuer bro_ai.py.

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
    else if (c == '\'') o += "&#39;";
    else o += c;
  }
  return o;
}

// Die Schrift auf dem Stick kennt keine Umlaute: ae, oe, ue, ss
String asciiOnly(const String& s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    uint8_t c = s[i];
    if (c == 0xC3 && i + 1 < s.length()) {
      uint8_t d = s[++i];
      if (d == 0xA4) o += "ae"; else if (d == 0xB6) o += "oe"; else if (d == 0xBC) o += "ue";
      else if (d == 0x84) o += "Ae"; else if (d == 0x96) o += "Oe"; else if (d == 0x9C) o += "Ue";
      else if (d == 0x9F) o += "ss"; else o += '?';
    } else if (c >= 0x80) {
      if ((c & 0xC0) != 0x80) o += '?';   // anderes Sonderzeichen: nur ein ?
    } else if (c >= 0x20) {
      o += (char)c;
    }
  }
  return o;
}

void sendJson(int code, const String& body) {
  server.send(code, "application/json; charset=utf-8", body);
}

// Einrichtung, Kopplung und Update immer quer zeichnen
void forceLandscape() {
  cv = &canvasL;
  if (curRot != 1) {
    curRot = 1;
    M5.Display.setRotation(1);
    M5.Display.fillScreen(TFT_BLACK);
  }
}

// ---------- WLAN-Einrichtung (eigenes WLAN "BRO-AI-Setup") ----------

const char PAGE_STYLE[] PROGMEM = R"rawliteral(<meta name=viewport content="width=device-width,initial-scale=1">
<style>body{font-family:sans-serif;background:#05070b;color:#e8eef5;max-width:420px;margin:auto;padding:16px}
h1{color:#00e5ff;font-size:24px}label{display:block;margin-top:14px;color:#8aa}input,select,button{width:100%;font-size:17px;padding:10px;margin-top:4px;border-radius:10px;border:1px solid #234;background:#0c1118;color:#fff;box-sizing:border-box}
button{background:#00b8d4;color:#000;font-weight:bold;border:0;margin-top:18px}.k{color:#8aa;font-size:14px}</style>)rawliteral";

void handleSetupRoot() {
  String p = F("<!DOCTYPE html><html><head><meta charset=utf-8><title>BRO AI einrichten</title>");
  p += FPSTR(PAGE_STYLE);
  p += F("</head><body><h1>BRO AI einrichten</h1><form method=post action=/save>"
         "<label>WLAN</label><select name=ssid>");
  p += scanOptions;
  p += F("</select><label>oder WLAN-Name selbst eintippen</label><input name=ssid2 placeholder='nur wenn es oben fehlt'>"
         "<label>WLAN-Passwort</label><input name=pass type=password>"
         "<label>Stadt f&uuml;r das Wetter</label><input name=city value='");
  p += htmlEscape(String(CITY));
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
         "<p class=k>Danach ist er im Heimnetz unter <b>http://");
  p += hostName;
  p += F(".local</b> erreichbar.</p></body></html>");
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

void drawSetupScreen() {
  forceLandscape();
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString("BRO AI", 5, 5);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString("WLAN EINRICHTEN", 120 - canvas.textWidth("WLAN EINRICHTEN") / 2 + 20, 5);

  // QR-Code: mit der Handy-Kamera scannen = mit dem Einrichtungs-WLAN verbinden
  canvas.fillRoundRect(3, 18, 114, 114, 6, TFT_WHITE);
  canvas.qrcode("WIFI:T:nopass;S:BRO-AI-Setup;;", 8, 23, 104);

  canvas.setFont(&fonts::Font2);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString("1. QR scannen", 124, 20);
  canvas.drawString("   oder WLAN:", 124, 37);
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString(SETUP_AP, 124, 54);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString("2. WLAN, Pass-", 124, 74);
  canvas.drawString("   wort, Stadt", 124, 91);
  canvas.setTextColor(TFT_YELLOW);
  canvas.drawString("B = ohne WLAN", 124, 113);
  canvas.setFont(&fonts::Font0);
  canvas.pushSprite(0, 0);
}

void startSetupMode() {
  setupMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.disconnect();
  delay(100);
  scanWifi();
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
  drawSetupScreen();
}

// B in der Einrichtung: ohne WLAN weiter (SOLO). Einrichten geht spaeter ueber das Menue.
void leaveSetupMode() {
  dns.stop();
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  setupMode = false;
  wifiSolo = true;
  desktopMode = false;           // nur vorlaeufig, wird nicht gespeichert
  showToast("Ohne WLAN: SOLO");
  drawFace();
}

// Menue "WLAN neu": gespeichertes WLAN loeschen und neu starten -> Einrichtung
void resetWifi() {
  prefs.remove("ssid");
  prefs.remove("pass");
  delay(300);
  ESP.restart();
}

// ---------- Schnittstelle im Heimnetz ----------

bool tokenOk() {
  if (pairedToken.length() == 0 || server.arg("token") != pairedToken) {
    sendJson(403, "{\"error\":\"nicht gekoppelt\"}");
    return false;
  }
  pcContact();
  return true;
}

void handleInfo() {
  String b = "{\"name\":\"BRO AI\",\"model\":\"bro-ai\",\"host\":\"";
  b += hostName;
  b += "\",\"version\":\"";
  b += FW_VERSION;
  b += "\",\"paired\":";
  b += pairedToken.length() ? "true" : "false";
  b += ",\"pc\":\"" + jsonEscape(pairedName) + "\",\"online\":";
  b += isPcOnline() ? "true" : "false";
  b += ",\"ota\":true,\"smart\":true}";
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
  if (n.length() > 20) n = n.substring(0, 20);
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
  askDrawn = false;
  PLAY(SND_SURPRISED);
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
    pcContact();
    screen = SCREEN_FACE;
    String hi = "Hallo " + asciiOnly(pairedName) + "!";
    startReaction(REACT_HAPPY, 2500);
    say(hi.c_str(), 4000);
  } else {
    pairResultState = 2;
  }
  drawFace();
}

// Befehl vom PC (alte Befehle und /api/state)
void pcCommand(BuddyState newState) {

  pcContact();
  pcState = newState;  // NEU 10.1: merken, auch im SOLO-Modus

  bool wasOnline = shownOnline;
  shownOnline = isPcOnline();

  if (desktopMode && state != newState) {
    setState(newState);
  } else if (wasOnline != shownOnline) {
    drawFace();
  }
}

// PC faehrt herunter -> sofort schlafen und OFFLINE
void pcShutdown() {
  pcSeen = false;
  shownOnline = false;
  pcState = IDLE;
  if (desktopMode) {  // im SOLO-Modus bleiben die Augen offen
    state = IDLE;
    blinking = false;
    PLAY(SND_SLEEP);
    if (screen == SCREEN_FACE) {
      startReaction(REACT_YAWN, 2400);   // NEU 10.8
      say("Gute Nacht!", 2400);
    }
  }
  drawFace();
}

void handleApiState() {
  if (!tokenOk()) return;
  String m = server.arg("mode");
  if (m == "active") pcCommand(ACTIVE);
  else if (m == "look") pcCommand(LOOK);
  else if (m == "sleep" || m == "idle") pcCommand(IDLE);
  else if (m == "angry") pcCommand(ANGRY);
  else if (m == "break") {
    pcCommand(ACTIVE);
    sayLater("Da bist du ja wieder!", 2000, 4000);
  } else if (m == "shutdown") pcShutdown();
  else {
    sendJson(400, "{\"error\":\"mode: active, look, sleep, break, angry oder shutdown\"}");
    return;
  }
  sendJson(200, "{\"ok\":true}");
}

void handleSay() {
  if (!tokenOk()) return;
  String t = asciiOnly(server.arg("text"));
  t.trim();
  if (t.length() > 31) t = t.substring(0, 31);
  if (t.length()) {
    if (screen == SCREEN_FACE) drawFace();
    say(t.c_str(), 5000);
    interact(2);
  }
  sendJson(200, "{\"ok\":true}");
}

void unpair() {
  pairedToken = "";
  pairedName = "";
  prefs.remove("token");
  prefs.remove("pcname");
}

void handleUnpair() {
  if (!tokenOk()) return;
  unpair();
  sendJson(200, "{\"ok\":true}");
}

// ---------- Update uebers WLAN ----------
// 1. BRO AI Connect: schickt die neue Firmware mit dem Kopplungs-Schluessel (/api/update?token=...)
// 2. Browser: http://<name>.local/update -> "Update erlauben" -> an BRO M5 = Ja -> .bin hochladen
// Bricht das Hochladen ab, bleibt die alte Version einfach drauf.

void drawUpdateScreen(int pct, const char* line) {
  forceLandscape();
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString("BRO AI", 5, 5);
  canvas.setTextSize(2);
  const char* t = "Update laeuft";
  canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 30);
  canvas.drawRoundRect(20, 60, 200, 14, 7, TFT_DARKGREY);
  if (pct > 0) canvas.fillRoundRect(20, 60, 4 + pct * 196 / 100, 14, 7, TFT_CYAN);
  char buf[8];
  snprintf(buf, sizeof(buf), "%d %%", pct);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(buf, (240 - canvas.textWidth(buf)) / 2, 82);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_LIGHTGREY);
  canvas.drawString(line, (240 - canvas.textWidth(line)) / 2, 112);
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
  askDrawn = false;
  PLAY(SND_SURPRISED);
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
  drawFace();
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
    if (byToken) pcContact();
    updTotal = server.arg("size").toInt();
    updDone = 0;
    updLastPct = -1;
    M5.Speaker.stop();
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
    if (updError != "nicht erlaubt") say("Update fehlgeschlagen", 5000);
    drawFace();
  }
}

const char UPDATE_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html><html><head><meta charset=utf-8><title>BRO AI Update</title>%STYLE%</head><body>
<h1>BRO AI Update</h1><p class=k>Installiert: Version %VER%</p><p id=msg></p>
<div id=s1><button onclick=ask()>Update erlauben</button><p class=k>BRO fragt dann auf dem Display nach (M5 = Ja).</p></div>
<div id=s2 hidden><label>Firmware-Datei (.bin)</label><input type=file id=f accept=.bin><button onclick=up()>Hochladen</button>
<progress id=p max=100 value=0 style="width:100%;height:22px;margin-top:14px"></progress></div>
<script>
let key='';
const $=id=>document.getElementById(id);
function msg(t){$('msg').textContent=t}
async function j(u){let r=await fetch(u);return r.json()}
async function ask(){let n=Math.random().toString(36).slice(2,12);let r=await j('/api/update/request?nonce='+n);
 if(r.state!='waiting'){msg('Gerade besetzt, gleich nochmal versuchen.');return}
 msg('Bitte an BRO M5 drücken (Ja) ...');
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
  server.on("/", []() {
    server.send(200, "text/plain", String("BRO AI ") + FW_VERSION + " ONLINE!");
  });

  // alte Befehle (wie bisher, z. B. fuer bro_ai.py)
  server.on("/active", []() { pcCommand(ACTIVE); server.send(200, "text/plain", "BRO AI ist freundlich!"); });
  server.on("/happy",  []() { pcCommand(ACTIVE); server.send(200, "text/plain", "BRO AI freut sich!"); });
  server.on("/typing", []() { pcCommand(TYPING); server.send(200, "text/plain", "BRO AI arbeitet freundlich!"); });
  server.on("/work",   []() { pcCommand(TYPING); server.send(200, "text/plain", "BRO AI ist im Work-Modus!"); });
  server.on("/look",   []() { pcCommand(LOOK); server.send(200, "text/plain", "BRO AI sucht dich!"); });
  server.on("/idle",   []() { pcCommand(IDLE); server.send(200, "text/plain", "BRO AI schlaeft!"); });
  server.on("/sleep",  []() { pcCommand(IDLE); server.send(200, "text/plain", "BRO AI schlaeft!"); });
  server.on("/break",  []() {
    pcCommand(ACTIVE);
    sayLater("Da bist du ja wieder!", 2000, 4000);   // NEU 10.8: nach langer Pause
    server.send(200, "text/plain", "BRO AI macht Pause!");
  });
  server.on("/angry",  []() { pcCommand(ANGRY); server.send(200, "text/plain", "BRO AI ist sauer!"); });
  server.on("/shutdown", []() { pcShutdown(); server.send(200, "text/plain", "BRO AI schlaeft, PC ist aus!"); });

  // NEU 13.0: Schnittstelle fuer BRO AI Connect
  server.on("/api/info", handleInfo);
  server.on("/api/pair", handlePair);
  server.on("/api/pair/status", handlePairStatus);
  server.on("/api/state", handleApiState);
  server.on("/api/say", handleSay);
  server.on("/api/unpair", handleUnpair);
  server.on("/update", handleUpdatePage);
  server.on("/api/update/request", handleUpdateRequest);
  server.on("/api/update/status", handleUpdateStatus);
  server.on("/api/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
  server.onNotFound([]() { sendJson(404, "{\"error\":\"unbekannt\"}"); });
  server.begin();
}

// Name im Netz (z. B. bro-ai-3f2a.local) starten, sobald das WLAN da ist
void updateNetwork() {
  bool on = WiFi.status() == WL_CONNECTED;
  if (on && !mdnsStarted) {
    if (MDNS.begin(hostName)) {
      MDNS.addService("http", "tcp", 80);
      MDNS.addService("broai", "tcp", 80);          // daran erkennt BRO AI Connect den BRO
      MDNS.addServiceTxt("broai", "tcp", "model", "bro-ai");
      MDNS.addServiceTxt("broai", "tcp", "version", FW_VERSION);
      mdnsStarted = true;
    }
  }
  if (!on && mdnsStarted) {
    MDNS.end();
    mdnsStarted = false;
  }
  if (pairPending && millis() >= pairUntil) finishPairing(false);   // niemand hat gedrueckt
  if (updAskPending && millis() >= updAskUntil) finishUpdAsk(false);
  if (restartAt && millis() >= restartAt) ESP.restart();
}

// Frage auf dem Display: Koppeln? / Update erlauben?  M5 = Ja, B = Nein
void drawAskBox() {
  forceLandscape();
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString("BRO AI", 5, 5);

  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  const char* t = pairPending ? "Koppeln?" : "Update erlauben?";
  canvas.drawString(t, (240 - canvas.textWidth(t)) / 2, 20);
  String who = pairPending ? asciiOnly(pairName) : String("Browser");
  canvas.setTextColor(TFT_CYAN);
  canvas.drawString(who, (240 - canvas.textWidth(who)) / 2, 46);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_LIGHTGREY);
  const char* l = pairPending ? "moechte sich mit BRO verbinden" : "moechte eine neue Firmware aufspielen";
  canvas.drawString(l, (240 - canvas.textWidth(l)) / 2, 72);

  canvas.fillRoundRect(10, 94, 104, 32, 8, TFT_DARKGREEN);
  canvas.fillRoundRect(126, 94, 104, 32, 8, TFT_MAROON);
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString("M5: Ja", 62 - canvas.textWidth("M5: Ja") / 2, 103);
  canvas.drawString("B: Nein", 178 - canvas.textWidth("B: Nein") / 2, 103);
  canvas.setTextSize(1);
  canvas.pushSprite(0, 0);
}

// laeuft eine Frage? Dann Tasten dafuer benutzen (true = Rest der Schleife auslassen)
bool handleAsk() {
  if (!pairPending && !updAskPending) return false;
  if (!askDrawn) {
    askDrawn = true;
    drawAskBox();
  }
  bool yes = M5.BtnA.wasClicked();
  bool no = M5.BtnB.wasClicked();
  if (yes || no) {
    PLAY(SND_CLICK);
    if (pairPending) finishPairing(yes);
    else finishUpdAsk(yes);
  }
  return true;
}

// NEU 13.0: Einstellungen > Verbindung
void drawNetInfo() {
  canvas.fillSprite(TFT_BLACK);
  drawHeader();
  canvas.setFont(&fonts::Font2);
  int y = 20;
  auto line = [&](const char* k, const String& v, uint16_t c) {
    canvas.setTextColor(TFT_DARKGREY);
    canvas.drawString(k, 6, y);
    canvas.setTextColor(c);
    canvas.drawString(v, 62, y);
    y += 18;
  };
  bool on = WiFi.status() == WL_CONNECTED;
  line("Name", String(hostName) + ".local", TFT_CYAN);
  line("WLAN", wifiSsid.length() ? asciiOnly(wifiSsid) : String("nicht eingerichtet"), on ? TFT_WHITE : TFT_RED);
  line("IP", on ? WiFi.localIP().toString() : String("nicht verbunden"), on ? TFT_WHITE : TFT_RED);
  if (pairedToken.length())
    line("Laptop", asciiOnly(pairedName) + (isPcOnline() ? " (online)" : " (offline)"), isPcOnline() ? TFT_GREEN : TFT_LIGHTGREY);
  else
    line("Laptop", "nicht gekoppelt", TFT_LIGHTGREY);
  line("Version", String("BRO AI ") + FW_VERSION, TFT_WHITE);
  canvas.setTextColor(TFT_DARKGREY);
  canvas.drawString("M5 = zurueck", 6, 116);
  canvas.setFont(&fonts::Font0);
  canvas.setTextColor(TFT_CYAN);
  drawToast();
  canvas.pushSprite(0, 0);
}

// Wetter-Stadt ohne Umlaute fuer die Anzeige
const char* cityShow() {
  static String s;
  s = asciiOnly(String(CITY));
  if (s.length() == 0) s = "Stadt fehlt";
  return s.c_str();
}

// WLAN, Stadt, Kopplung laden; Name im Netz aus der Geraete-Nummer
void loadNetSettings() {
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");
  String c = prefs.getString("city", "");
  strncpy(CITY, c.c_str(), sizeof(CITY) - 1);
  CITY[sizeof(CITY) - 1] = 0;
  pairedToken = prefs.getString("token", "");
  pairedName = prefs.getString("pcname", "");
  uint64_t mac = ESP.getEfuseMac();
  snprintf(hostName, sizeof(hostName), "bro-ai-%02x%02x", (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));
}

// =================================
// SETUP
// =================================

void setup() {

  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(1);

  // NEU 10.1: gespeicherten Desktop-Modus laden
  prefs.begin("broai", false);
  desktopMode = prefs.getBool("desktop", true);
  micWanted = prefs.getBool("mic", true);   // NEU 10.7
  quietWanted = prefs.getBool("quiet", true);   // NEU 11.2
  portraitWanted = prefs.getBool("portrait", false);   // NEU 11.5
  loadNetSettings();                        // NEU 13.0: WLAN, Stadt, Kopplung
  loadRecords();                            // NEU 10.8
  loadSlotCoins();                          // NEU 11.0
  meteorBest = prefs.getInt("meteorbest", 0);   // NEU 11.7
  fishBest = prefs.getInt("fishbest", 0);       // NEU 11.8
  drinkWanted = prefs.getBool("drink", false);  // NEU 12.0
  nextDrink = millis() + DRINK_EVERY;
  brushStars = prefs.getInt("brushstars", 0);
  lvlOffX = prefs.getFloat("lvlox", 0);
  lvlOffY = prefs.getFloat("lvloy", 0);
  lvlOffR = prefs.getFloat("lvlor", 0);

  // NEU 10.8: B lang (1,5 s) = Rekorde loeschen (im Labyrinth)
  M5.BtnB.setHoldThresh(1500);

  // NEU 10.2: "lang druecken" ab 0,8 Sekunden
  M5.BtnA.setHoldThresh(800);

  // NEU 9.9: Ton und LED
  M5.Speaker.begin();
  M5.Speaker.setVolume(160);
  pinMode(LED_PIN, OUTPUT);
  setLed(0);

  canvas.setColorDepth(16);

  if (!canvas.createSprite(240, 135)) {

    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_RED);
    M5.Display.drawString("BRO AI: Speicherfehler", 10, 50);

    while (true) delay(1000);
  }

  // NEU 11.5: zweites Bild fuer hochkant (im Zusatzspeicher, wenn vorhanden)
  canvasP.setColorDepth(16);
  canvasP.setPsram(true);
  portraitOk = canvasP.createSprite(135, 240);
  if (!portraitOk) {
    canvasP.setPsram(false);
    portraitOk = canvasP.createSprite(135, 240);
  }

  randomSeed(micros());

  canvas.fillSprite(TFT_BLACK);
  canvas.setTextColor(TFT_CYAN);
  String bootText = String("BRO AI ") + FW_VERSION + " STARTET...";
  canvas.drawString(bootText, (240 - canvas.textWidth(bootText)) / 2, 60);
  canvas.pushSprite(0, 0);

  // NEU 13.0: noch kein WLAN gespeichert -> Einrichtung am Handy
  if (wifiSsid.length() == 0) {
    startSetupMode();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(hostName);
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());

    // NEU 11.1: hoechstens 10 s warten, sonst ohne WLAN (SOLO) starten
    uint32_t wifiStart = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - wifiStart < WIFI_START_WAIT) {
      delay(300);
    }

    if (WiFi.status() == WL_CONNECTED) {
      configTzTime(TIMEZONE, "fritz.box", "pool.ntp.org");
    } else {
      wifiSolo = true;
      desktopMode = false;          // nur vorlaeufig, wird nicht gespeichert
      nextWifiTry = millis() + 30000;
    }
    startApi();
  }


  uint32_t now = millis();

  nextBlink = now + 2500;
  nextLook = now + 1000;

  lastPcContact = now;

  batteryLevel = M5.Power.getBatteryLevel();
  nextBatteryCheck = now + 30000;

  // Wetter kurz nach dem Start zum ersten Mal holen
  nextWeatherUpdate = now + 5000;

  // NEU 10.7
  lastInteraction = now;
  nextMoodTick = now + 60000;
  nextLifeAct = now + 90000;

  booting = false;
  if (setupMode) return;   // NEU 13.0: erst einrichten

  PLAY(SND_START);
  // NEU 13.0: gerade ein Update gemacht? Dann kurz Bescheid sagen
  if (prefs.getString("prevver", "").length()) {
    prefs.remove("prevver");
    say((String("Update fertig: v") + FW_VERSION).c_str(), 4000);
  } else {
    say("Hallo! Ich bin BRO AI :)", 3500);   // 10.9: BRO AI
  }
  if (wifiSolo) {
    sayLater("Kein WLAN - ich spiele SOLO!", 7000, 3500);   // NEU 11.1
  }
  drawFace();
}


// =================================
// LOOP
// =================================

// NEU 11.3: Kopfstand erkennen -> Augen zukneifen und beschweren (Bild bleibt)
void updateUpsideDown() {

  uint32_t now = millis();

  if (screen != SCREEN_FACE || state == IDLE) {   // 11.4: nicht im Schlaf
    upsideDown = false;
    upsideSince = 0;
    return;
  }

  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float sx, sy;
  screenTilt(ax, ay, sx, sy);   // 11.5: positiv = Unterkante zeigt nach unten

  if (!upsideDown) {
    if (sy < UPSIDE_LEVEL) {
      if (upsideSince == 0) upsideSince = now;
      if (now - upsideSince > 700) {
        upsideDown = true;   // 11.3 Fix: Bild bleibt, wie es ist
        lastMotion = now;
        startReaction(REACT_UPSIDE, 3000);
        say("Hey! Ich steh Kopf!", 3000);
        nextUpsideSay = now + 4000;
      }
    } else {
      upsideSince = 0;
    }
    return;
  }

  // steht immer noch Kopf -> weiter meckern
  if (sy < 0.2f) {
    if (now >= nextUpsideSay) {
      const char* t[] = {"Dreh mich um!", "Mir wird schwindelig!", "Hilfe! Falsch rum!"};
      startReaction(REACT_UPSIDE, 3000);
      say(t[random(0, 3)], 3000);
      nextUpsideSay = now + 5000;
    }
    return;
  }

  // wieder richtig herum
  upsideDown = false;
  upsideSince = 0;
  reaction = REACT_NONE;
  lastMotion = now;
  imuIgnoreUntil = now + 800;
  say("Puh, danke!", 2000);
  PLAY(SND_WAKE);
  drawFace();
}

// NEU 11.3: Pupillen rollen beim Kippen mit (kehren langsam zur Mitte zurueck)
void updateTiltLook() {

  uint32_t now = millis();
  float ax, ay, az;
  M5.Imu.getAccel(&ax, &ay, &az);
  float sx, sy;
  screenTilt(ax, ay, sx, sy);   // 11.5: quer oder hochkant

  float dt = (lastTiltCalc == 0) ? 0 : (now - lastTiltCalc);
  lastTiltCalc = now;
  if (dt > 200) dt = 200;
  float a = dt / 1500.0f;                 // Ruhelage passt sich in ca. 1,5 s an
  tiltBaseX += (sx - tiltBaseX) * a;
  tiltBaseY += (sy - tiltBaseY) * a;

  float offX = sx - tiltBaseX;
  float offY = sy - tiltBaseY;

  if (fabsf(offX) > 0.12f || fabsf(offY) > 0.12f) {
    if (!tiltActive) interact(1);
    tiltActive = true;
    int lx = (int)(offX * 40), ly = (int)(offY * 25);
    if (lx > 14) lx = 14;
    if (lx < -14) lx = -14;
    if (ly > 7) ly = 7;
    if (ly < -7) ly = -7;
    lookX = lx;
    lookY = ly;
    nextLook = now + 800;
  } else if (tiltActive) {
    tiltActive = false;
    nextLook = now + 300;
  }
}

// NEU 11.3: im SOLO-Modus bei langer Stille einschlafen, bei Leben aufwachen
void updateStillSleep() {

  uint32_t now = millis();

  if (desktopMode) {
    soloSleep = false;
    return;
  }

  if (soloSleep) {
    if (now - lastInteraction < 3000) {   // 11.4: nur ein Tastendruck weckt ihn
      soloSleep = false;
      setState(ACTIVE);
    }
    return;
  }

  if (screen == SCREEN_FACE && reaction == REACT_NONE && state != IDLE && !musicPlaying() &&
      stillFor() >= STILL_SLEEP) {
    soloSleep = true;
    setState(IDLE);
  }
}

// NEU 11.1: ohne WLAN gestartet -> alle 30 s neu suchen; gefunden -> normal weiter
void updateWifiSolo() {

  if (!wifiSolo || wifiSsid.length() == 0) return;   // 13.0: ohne gespeichertes WLAN nicht suchen

  uint32_t now = millis();

  if (WiFi.status() == WL_CONNECTED) {
    wifiSolo = false;
    configTzTime(TIMEZONE, "fritz.box", "pool.ntp.org");
    desktopMode = prefs.getBool("desktop", true);   // gespeicherte Einstellung zurueck
    lastPcContact = now;
    nextWeatherUpdate = now + 5000;
    showToast("WLAN gefunden!");
    drawFace();
    return;
  }

  if (now >= nextWifiTry) {
    nextWifiTry = now + 30000;
    WiFi.disconnect();
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  }
}

void loop() {

  M5.update();

  // NEU 13.0: Einrichtung am Handy (B = ohne WLAN weiter)
  if (setupMode) {
    dns.processNextRequest();
    server.handleClient();
    if (M5.BtnB.wasClicked()) leaveSetupMode();
    delay(5);
    return;
  }

  server.handleClient();
  updateNetwork();    // NEU 13.0: Name im Netz, Fragen, Neustart nach Update
  if (handleAsk()) {  // NEU 13.0: "Koppeln?" / "Update erlauben?"
    delay(5);
    return;
  }
  updateAudio();   // NEU 10.7: Mikro <-> Lautsprecher
  updateSound();
  updateLed();
  updateWifiSolo();   // NEU 11.1
  updateDrink();      // NEU 12.0

  uint32_t now = millis();

  // =================================
  // NEU 10.2: TASTEN MIT MENUE
  // =================================

  // NEU 10.7: jeder Tastendruck = Beschaeftigung (B bei "Spielen?" extra)
  bool bUsed = false;

  if (M5.BtnB.wasClicked() && screen == SCREEN_FACE && drinkAsking) {

    bUsed = true;       // NEU 12.0: getrunken!
    drinkDone();

  } else if (M5.BtnB.wasClicked() && screen == SCREEN_FACE && act == ACT_ASKPLAY) {

    bUsed = true;
    act = ACT_NONE;
    interact(10);
    screen = SCREEN_MENU;
    menuLevel = 2;      // 12.0: gleich ins Spiele-Menue
    menuIndex = 0;
    PLAY(SND_HAPPY);
    drawFace();

  } else if (M5.BtnA.wasClicked() || M5.BtnA.wasHold() || M5.BtnB.wasClicked()) {
    interact(2);
  }

  if (M5.BtnA.wasHold()) {

    // M5 lang: Menue oeffnen, bzw. aus Menue/Wuerfeln zurueck zum Gesicht
    // NEU 11.2: aus den Einstellungen zurueck ins Hauptmenue
    if (screen == SCREEN_MENU && menuLevel != 0) {
      menuBackToMain();   // 12.0: aus jedem Untermenue zurueck
    } else if (screen == SCREEN_MENU || screen == SCREEN_DICE || screen == SCREEN_MAZE || screen == SCREEN_COIN ||
        screen == SCREEN_SLOT || screen == SCREEN_METEOR || screen == SCREEN_POTATO || screen == SCREEN_FISH ||
        screen == SCREEN_LEVEL || screen == SCREEN_BRUSH || screen == SCREEN_NETINFO) {
      screen = SCREEN_FACE;
    } else {
      screen = SCREEN_MENU;
      menuLevel = 0;
      menuIndex = 0;
    }
    reaction = REACT_NONE;
    blinking = false;
    diceRolling = false;
    coinFlipping = false;
    slotSpinning = false;
    imuIgnoreUntil = now + 800;

    PLAY(SND_MENU);
    drawFace();

    // NEU 11.0: nach einem Automat-Gewinn freut sich BRO
    if (slotCheer && screen == SCREEN_FACE) {
      slotCheer = false;
      startReaction(REACT_HAPPY, 3000);
    }

  } else if (M5.BtnA.wasClicked()) {

    imuIgnoreUntil = now + 800;

    if (screen == SCREEN_MENU) {

      menuSelect();

    } else if (screen == SCREEN_NETINFO) {

      screen = SCREEN_MENU;   // NEU 13.0: zurueck in die Einstellungen
      PLAY(SND_CLICK);
      drawFace();

    } else if (screen == SCREEN_DICE) {

      startDiceRoll();

    } else if (screen == SCREEN_COIN) {

      startCoinFlip();   // NEU 10.6

    } else if (screen == SCREEN_SLOT) {

      startSlotSpin();   // NEU 11.0

    } else if (screen == SCREEN_METEOR) {

      if (meteorState != 1) startMeteor();   // NEU 11.7

    } else if (screen == SCREEN_POTATO) {

      // NEU 11.7: neue Runde (nicht waehrend sie laeuft, nicht mitten im BUMM)
      if (potatoState == 0 || (potatoState == 2 && millis() - potatoBoomAt > 1200)) startPotato();

    } else if (screen == SCREEN_FISH) {

      fishButton();   // NEU 11.8

    } else if (screen == SCREEN_LEVEL) {

      levelZero();    // NEU 12.0: Nullpunkt setzen

    } else if (screen == SCREEN_BRUSH) {

      brushButton();  // NEU 12.0: Start / Pause / weiter

    } else if (screen == SCREEN_MAZE) {

      // geschafft -> naechstes Level, sonst neues Brett
      startBoard(boardWon ? boardLevel + 1 : boardLevel);
      PLAY(SND_CLICK);
      drawFace();

    } else {

      // blaettern: Gesicht -> Uhr -> Wetter -> Gesicht
      if (screen == SCREEN_FACE) screen = SCREEN_CLOCK;
      else if (screen == SCREEN_CLOCK) screen = SCREEN_WEATHER;
      else screen = SCREEN_FACE;

      reaction = REACT_NONE;
      blinking = false;
      lastClockSecond = 0;

      PLAY(SND_CLICK);
      drawFace();
    }
  }

  // B kurz: im Menue runter (sonst frei)
  if (M5.BtnB.wasClicked() && screen == SCREEN_MENU && !bUsed) {

    menuIndex = (menuIndex + 1) % menuCount();
    PLAY(SND_CLICK);
    drawFace();
  }

  // NEU 12.0: B in der Wasserwaage = Nullpunkt loeschen
  if (M5.BtnB.wasClicked() && screen == SCREEN_LEVEL) {
    levelReset();
  }

  // NEU 10.5: B im Labyrinth = gleiches Labyrinth nochmal (naechster Spieler)
  if (M5.BtnB.wasClicked() && screen == SCREEN_MAZE) {

    resetBoardRun();
    showToast("Nochmal!");
    PLAY(SND_CLICK);
    drawFace();
  }

  // NEU 10.8: B lang im Labyrinth = alle Rekorde loeschen
  if (M5.BtnB.wasHold() && screen == SCREEN_MAZE) {

    clearRecords();
    showToast("Rekorde geloescht");
    PLAY(SND_POUT);
    drawFace();
  }

  // NEU 10.8: bei ANGRY alle 3 Minuten erinnern
  if (state == ANGRY && screen == SCREEN_FACE && now >= nextAngrySay) {
    nextAngrySay = now + 3UL * 60 * 1000;
    say("Pause! Bitte! :(", 5000);
  }

  // Hinweis ausblenden
  if (toastUntil != 0 && now >= toastUntil) {
    toastUntil = 0;
    drawFace();
  }

  // ONLINE/OFFLINE geaendert -> neu zeichnen
  bool online = isPcOnline();

  if (online != shownOnline) {
    shownOnline = online;
    drawFace();
  }

  // Akkustand alle 30 Sekunden
  if (now >= nextBatteryCheck) {

    nextBatteryCheck = now + 30000;

    int level = M5.Power.getBatteryLevel();
    if (level > 100) level = 100;
    batteryLevel = level;
  }

  // NEU 9.9: Wetter alle 30 Minuten (bei Fehler nach 2 Minuten erneut)
  if (now >= nextWeatherUpdate) {

    updateWeather();
    nextWeatherUpdate = millis() + (weatherOk ? 30UL * 60 * 1000 : 2UL * 60 * 1000);

    if (screen == SCREEN_WEATHER) {
      drawFace();
    }
  }

  // Lange nichts vom PC gehoert -> einschlafen (nur im Desktop-Modus)
  if (now - lastPcContact >= PC_TIMEOUT) {
    pcState = IDLE;
    if (desktopMode && state != IDLE) {
      setState(IDLE);
    }
  }

  // NEU 9.9: Bewegungssensor
  updateMotion();

  // NEU 11.3: Kopfstand, Neigung, Einschlafen bei Stille
  updateUpsideDown();
  updateStillSleep();

  // Uhr: einmal pro Sekunde neu zeichnen
  if (screen == SCREEN_CLOCK) {

    time_t sec = time(nullptr);

    if (sec != lastClockSecond) {
      lastClockSecond = sec;
      drawClock();
    }

    delay(5);
    return;
  }

  // NEU 13.0: "Sicher? Nochmal" nach 3 s zuruecksetzen
  if (confirmItem >= 0 && now >= confirmUntil) {
    confirmItem = -1;
    if (screen == SCREEN_MENU) drawFace();
  }

  if (screen == SCREEN_WEATHER || screen == SCREEN_MENU || screen == SCREEN_NETINFO) {
    delay(5);
    return;
  }

  // NEU 10.4: Labyrinth
  if (screen == SCREEN_MAZE) {
    updateBoard();
    delay(2);
    return;
  }

  // NEU 11.7: neue Spiele
  if (screen == SCREEN_METEOR) {
    updateMeteor();
    delay(2);
    return;
  }

  if (screen == SCREEN_POTATO) {
    updatePotato();
    delay(2);
    return;
  }

  // NEU 11.8: Angeln
  if (screen == SCREEN_FISH) {
    updateFish();
    delay(2);
    return;
  }

  // NEU 12.0: Helfer
  if (screen == SCREEN_LEVEL) {
    updateLevel();
    delay(2);
    return;
  }

  if (screen == SCREEN_BRUSH) {
    updateBrush();
    delay(2);
    return;
  }

  // NEU 11.0: Automat-Animation
  if (screen == SCREEN_SLOT) {
    updateSlot();
    delay(5);
    return;
  }

  // NEU 10.6: Muenzwurf-Animation
  if (screen == SCREEN_COIN) {
    updateCoin();
    delay(5);
    return;
  }

  // NEU 10.2: Wuerfel-Animation
  if (screen == SCREEN_DICE) {
    updateDice();
    delay(5);
    return;
  }

  // NEU 9.9: Reaktion laeuft
  if (reaction != REACT_NONE) {

    if (now >= reactionUntil) {

      reaction = REACT_NONE;
      nextBlink = now + 1500;
      drawFace();

    } else if (reaction == REACT_DIZZY && now >= nextDizzyFrame) {

      nextDizzyFrame = now + 70;
      dizzyPhase++;
      drawFace();

    } else if ((reaction == REACT_YAWN || reaction == REACT_STRETCH) && now >= nextAnimFrame) {

      nextAnimFrame = now + 50;   // NEU 10.8: Gaehnen/Strecken fluessig
      drawFace();
    }

    delay(5);
    return;
  }

  if (state == IDLE) {

    // NEU 10.7: schwebende Z's
    if (now >= nextAnimFrame) {
      nextAnimFrame = now + 120;
      drawFace();
    }

    updateLife();  // Laune sinkt auch im Schlaf weiter
    delay(5);
    return;
  }

  // NEU 10.7: Laune und eigene Aktionen
  updateLife();

  // NEU 11.3: Augen folgen der Neigung (oder tanzen zur Musik)
  updateTiltLook();

  // Neue Blickrichtung (nicht beim Umschauen, Kippen oder Tanzen)
  if (now >= nextLook && act != ACT_LOOKAROUND && !tiltActive && !musicPlaying()) {

    int r = random(0, 100);

    if (state == LOOK && desktopMode) {
      lookX = lookX > 0 ? -12 : 12;      // NEU 13.0: sucht dich - links, rechts, links ...
      lookY = random(-4, 5);
      nextLook = now + random(700, 1300);
    } else if (r < 10) {
      lookX = random(0, 2) ? 12 : -12;   // NEU 10.7: schneller Seitenblick
      lookY = 0;
      nextLook = now + 350;
    } else if (r < 12) {
      lookX = 0;                         // NEU 10.7: kurz schielen
      lookY = 2;
      crossUntil = now + 900;
      nextLook = now + 1000;
    } else {
      lookX = random(-7, 8);
      lookY = random(-4, 5);
      nextLook = now + random(1000, 2500);
    }

    if (!blinking) {
      drawFace();
    }
  }

  // Blinzeln starten
  if (!blinking && now >= nextBlink) {

    if (!doubleBlinkPending && random(0, 100) < 6) {

      // NEU 10.7: zwinkern statt blinzeln
      winkEye = random(0, 2);
      winkUntil = now + 400;
      nextBlink = now + random(3000, 6000);

    } else {

      blinking = true;
      blinkStart = now;
    }

    drawFace();
  }

  // Augen wieder oeffnen
  if (blinking && now - blinkStart >= 160) {

    blinking = false;

    drawFace();

    // NEU 10.7: manchmal zweimal schnell hintereinander
    if (!doubleBlinkPending && random(0, 100) < 20) {
      doubleBlinkPending = true;
      nextBlink = now + 180;
    } else {
      doubleBlinkPending = false;
      nextBlink = now + random(2500, 5000);
    }
  }

  // NEU 10.7: Atmen/Aktionen fluessig zeichnen
  if (now >= nextAnimFrame && !blinking) {
    nextAnimFrame = now + 60;
    drawFace();
  }

  delay(5);
}
