// Entwicklungsprojekt Wordclock

// Externe Bibliotheken
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>
#include <Wire.h>
#include <EEPROM.h>
#include <WebServer.h> 
#include <DNSServer.h>
#include <ESPmDNS.h>
#include "state.h"    
#include "website.h"
#include "api_endpoints.h"

// Funktionen
void loadConfigData();
bool saveConfigData();
void resetConfigData();
void clearLedRange(int ArraySize, const int Addr[][2], unsigned int *Array);
void setLedRange(int Pointer, const int Addr[][2], unsigned int *Array, int Value);
void handleWebRequest();
void handle404Error();
void handleSaveConfig();
void handleRefreshData();
void logInvalidRequest();
void updateDisplayAfterConfigChange();
int parseIntParameter(String ID);
String getParameterValue(String ID);
float calculateRedFade(int Red, int Green, int Blue);
float calculateGreenFade(int Red, int Green, int Blue);
float calculateBlueFade(int Red, int Green, int Blue);
void sendTimeRequest();
long parseNtpResponse(byte NtpData[]);
void transmitNtpPacket(IPAddress& address);
unsigned int calculateWeekday(unsigned long tage1900);
unsigned int calculateYear(unsigned long sec1900);
bool isLeapYear(unsigned int jahr);
int getMonthFromDay(int tg_nr, bool schaltjn);

const int BRIGHTNESS = 48; // 20% Helligkeit

// === WS2812B ===
const int Pin = 21; // GPIO 

// Uhr mit Zusatzminuten + Sonder-LEDs
const int Numbers = 117;


// === Access Point ===
const char SSID_AccessPoint[] = "WordClock";
const char Password_AccessPoint[] = "WordClock";
const char WebserverURL[] = "www.wordclock.local";


// === RGB-Werte & Helligkeit ===
unsigned int colorRed = 20;     // ROT
unsigned int colorGreen = 20;   // GRÜN
unsigned int colorBlue = 18;    // BLAU


// === Nachtmodus ===
unsigned int EnableNightMode = 0;  // Freigabe
unsigned int TimeDisplayOff = 0;   // Ausschaltzeit
unsigned int TimeDisplayOn = 0;    // Einschaltzeit


// === Lokale UTC-Zeit (offline fallback) ===
const unsigned int localaktstunde = 11;   // Stunde
const unsigned int localaktminute = 0;    // Minute
const unsigned int localaktsekunde = 0;   // Sekunde
const unsigned int localutcx = 1;         // UTC+1 Winterzeit


// === Debug ===
const bool debug = LOW;
const bool logRelevantEvents = HIGH;

// === Konstanten (Netzwerk) ===
const unsigned int DNSPort = 53;
const unsigned int HTTPPort = 80;

const char* NtpServerName = "de.pool.ntp.org";
const int HTTPRequest = 200, HTTPPost = 303, HTTPNotFound = 404;
const unsigned int NtpPaketSize = 48;
byte NtpPaketBuffer[NtpPaketSize];
// Zeitkonstanten [ms]
const unsigned long secondperday = 86400, secondperhour = 3600, secondperminute = 60;
const unsigned long minuteperhour = 60, millisecondpersecond = 1000;
const unsigned long IntervallUdp = 20, IntervallDebug = 10000, IntervallFade = 3;

unsigned int tageImMonat[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
const int ersteLED = 0, letzteLED = Numbers - 1;
const float currentPerRgbValue = 0.0795;
const int NumberOfHours = 12, NumberOfMinute = 4, NumberOfAddMinutes = 4, NumberOfSpecialChar = 2;
  

// === LED-Adressenbereiche ===
const int HourAddr[NumberOfHours][2] = {{49,53},{60,63},{62,65},{67,70},{77,80},{73,76},{104,108},{55,60},{89,92},{81,84},{93,96},{85,87}};
const int MinuteAddr[NumberOfMinute][2] = {{7,10},{18,21},{26,32},{11,17}};
const int ToPastAddr[NumberOfSpecialChar][2] = {{38,41},{35,37}};
const int HalfFullHourAddr[NumberOfSpecialChar][2] = {{44,47},{99,101}};
const int EsIstAddr[NumberOfSpecialChar][2] = {{0,1},{3,5}};
const int AddMinutesAddr[NumberOfAddMinutes][2] = {{110,110},{111,111},{112,112},{113,113}};
const int SpecialCharAddr[3][2] = {{114,114},{115,115},{116,116}}; // Glocke, Alarm, Timer

// Zeittabelle mit Takt volle 5 Minuten 
int TimeTable[60][4] = { {0,0,0,2},{1,0,0,2},{2,0,0,2},{3,0,0,2},{4,0,0,2},{5,1,1,0},{6,1,1,0},{7,1,1,0},{8,1,1,0},{9,1,1,0},
                         {10,2,1,0},{11,2,1,0},{12,2,1,0},{13,2,1,0},{14,2,1,0},{15,3,1,0},{16,3,1,0},{17,3,1,0},{18,3,1,0},{19,3,1,0},
                         {20,4,1,0},{21,4,1,0},{22,4,1,0},{23,4,1,0},{24,4,1,0},{25,1,2,1},{26,1,2,1},{27,1,2,1},{28,1,2,1},{29,1,2,1},
                         {30,0,0,1},{31,0,0,1},{32,0,0,1},{33,0,0,1},{34,0,0,1},{35,1,1,1},{36,1,1,1},{37,1,1,1},{38,1,1,1},{39,1,1,1},
                         {40,4,2,0},{41,4,2,0},{42,4,2,0},{43,4,2,0},{44,4,2,0},{45,3,2,0},{46,3,2,0},{47,3,2,0},{48,3,2,0},{49,3,2,0},
                         {50,2,2,0},{51,2,2,0},{52,2,2,0},{53,2,2,0},{54,2,2,0},{55,1,2,0},{56,1,2,0},{57,1,2,0},{58,1,2,0},{59,1,2,0} };


// === VARIABLEN ===

int i = 0;
int z = 0;
int x = 0;
int y = 0;

unsigned long newsecsSince1900 = 0;
unsigned long oldsecsSince1900 = 0;

unsigned int oldstunde = 99;
unsigned int oldmezstunde = 0;
unsigned int oldminute = 99;

unsigned int aktstunde = 0;
unsigned int aktminute = 0;
unsigned int aktsekunde = 0;

unsigned int mezaktstunde = 0;
unsigned int mezaktstunde24 = 0;
unsigned int mezaktminute = 0;
unsigned int mezaktsekunde = 0;

unsigned long newtageSeit1900 = 0;
unsigned long oldtageSeit1900 = 0;
unsigned int newschaltTage = 0;

unsigned int wochenTag = 0;

unsigned int datumTag = 0;
unsigned int datumMonat = 0;
unsigned int datumJahr = 0;

unsigned int tagNummer = 0;

unsigned int utcx = 0;

unsigned int oldschaltTage = 0;
bool schaltJahr = LOW;
bool sonderFall366 = LOW;

unsigned long lastmillisDebug = 0;
unsigned long lastmillisWifiStatus = 0;
unsigned long lastmillisSecond = 0;
unsigned long lastmillisdifferenz = 0;
unsigned long lastmillisFade = 0;

unsigned int red = 0;
unsigned int green = 0;
unsigned int blue = 0;

float newredminus = 0.0;
float newgreenminus = 0.0;
float newblueminus = 0.0;

float newredplus = 0.0;
float newgreenplus = 0.0;
float newblueplus = 0.0;

float fadevaluered = 1.0;
float fadevaluegreen = 1.0;
float fadevalueblue = 1.0;

unsigned int currentPerLed = 0, pointer = 0;
unsigned int newletter[Numbers], showletter[Numbers], changeletter[Numbers];
bool lastFadeJustCompleted = false, newdisplay = LOW, setDisplayOff = LOW, NoWifi = LOW;
bool powerInterruptActive = false, powerOffTriggered = false;
bool nightClockLedsForcedOff = false;



//IP-Adressen
IPAddress TimeServerIP;
//IP Adressen Access Point
IPAddress IPAdress_AccessPoint(192,168,10,2);
IPAddress Gateway_AccessPoint(192,168,10,0);     
IPAddress Subnetmask_AccessPoint(255,255,255,0);

//Neopixel
Adafruit_NeoPixel pixels = Adafruit_NeoPixel(Numbers, Pin, NEO_GRB + NEO_KHZ800);

//Webserver
//ESP8266WebServer Webserver(HTTPPort);
WebServer Webserver(HTTPPort);

DNSServer DnsServer;
Parameter_t Parameter;
volatile unsigned long parameterPostCounter = 0, ledChangePostCounter = 0, powerChangePostCounter = 0, 
                       timerChangePostCounter = 0, notificationChangePostCounter = 0, 
                       nightModeChangePostCounter = 0, alarmChangePostCounter = 0, 
                       timerEnableArgPostCounter = 0, alarmEnableArgPostCounter = 0;

void PowerInterruptHandler() {
  powerInterruptActive = true;
  powerOffTriggered = true;
  if(debug == HIGH) Serial.println("[INTERRUPT] Power-OFF Interrupt ausgelöst!");
}

void TurnOffAllLeds() {
  for(int i = ersteLED; i <= letzteLED; i++) {
    showletter[i] = 0;
    changeletter[i] = 2;
    pixels.setPixelColor(i, pixels.Color(0, 0, 0));
  }
  pixels.show();
  newdisplay = LOW;
  if(debug == HIGH) Serial.println("[INTERRUPT] Alle LEDs ausgeschaltet. Uhr läuft weiter!");
}


// === WECKER FUNKTION ===

// Wecker-Status Variable
// Alarm-Status Variable
bool alarmTriggered = false;  // Flag ob Wecker gerade aktiv ist

// Benachrichtigungs-Status Variable
// LED folgt direkt den Flags notificationEnable und newNotification.

// Timer-Status Variable
bool timerTriggered = false;  // Flag ob Timer gerade aktiv ist

void CheckAndHandleAlarm() {
  static bool alarmLatched = false;
  static int lastAlarmEnableState = -1;
  const int alarmLedIndex = 115;

  int currentAlarmEnableState = (Parameter.alarmEnable == 1) ? 1 : 0;
  if (logRelevantEvents == HIGH) {
    if (lastAlarmEnableState == -1) {
      lastAlarmEnableState = currentAlarmEnableState;
    } else if (lastAlarmEnableState == 0 && currentAlarmEnableState == 1) {
      Serial.print("[ALARM] AKTIVIERT ");
      Serial.print(Parameter.alarmTimeStunden);
      Serial.print(":");
      Serial.println(Parameter.alarmTimeMinuten);
      lastAlarmEnableState = currentAlarmEnableState;
    } else if (lastAlarmEnableState != currentAlarmEnableState) {
      lastAlarmEnableState = currentAlarmEnableState;
    }
  }

  unsigned long currentPost = parameterPostCounter;
  bool alarmChangedThisPost = (alarmChangePostCounter == currentPost);
  bool nonAlarmChangedThisPost = (ledChangePostCounter == currentPost) ||
                                 (powerChangePostCounter == currentPost) ||
                                 (nightModeChangePostCounter == currentPost) ||
                                 (timerChangePostCounter == currentPost) ||
                                 (notificationChangePostCounter == currentPost);
  bool hasAlarmOnlyChangePost = alarmChangedThisPost && !nonAlarmChangedThisPost;
  bool hasExplicitAlarmResetPost = (alarmEnableArgPostCounter == currentPost) && hasAlarmOnlyChangePost;

  // Alarm-Reset: sobald Alarm aktiv ist und alarmEnable auf 0 steht.
  // Mit neuer App bedeutet das der jeweilige Reset-Button.
  bool alarmResetRequested = (Parameter.alarmEnable == 0) && alarmTriggered && hasExplicitAlarmResetPost;

  if(alarmResetRequested) {
    if(logRelevantEvents == HIGH) {
      Serial.print("[ALARM] ZURUECKGESETZT ");
      Serial.print(mezaktstunde24); Serial.print(":");
      Serial.println(mezaktminute);
    }
    alarmTriggered = false;
    alarmLatched = false;
  }

  // Bei Power-Off oder Interrupt: LED aus, aber Status erhalten
  if(Parameter.powerOn == 0 || powerInterruptActive) {
    pixels.setPixelColor(alarmLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
    return;
  }

  // Alarm ist aktiviert (alarmEnable = 1)
  // Prüfe ob aktuelle Zeit = Wecker-Zeit und noch nicht gelatched
    if(Parameter.alarmEnable == 1 &&
      mezaktstunde24 == Parameter.alarmTimeStunden && 
     mezaktminute == Parameter.alarmTimeMinuten &&
     !alarmLatched) {
    
    alarmLatched = true;
    alarmTriggered = true;
    
    if(logRelevantEvents == HIGH) {
      Serial.print("[ALARM] AUSGELOEST ");
      Serial.print(mezaktstunde24); Serial.print(":");
      Serial.println(mezaktminute);
    }
  }

  // Wenn wir die Zielzeit verlassen haben, Latch zurücksetzen
  if(alarmLatched && !(mezaktstunde24 == Parameter.alarmTimeStunden && 
                       mezaktminute == Parameter.alarmTimeMinuten)) {
    alarmLatched = false;
  }

  // LED blinken wenn Alarm ausgelöst wurde
  if(alarmTriggered) {
    // Blinken: 500ms an, 500ms aus (auch im Nachtmodus!)
    unsigned long blinkInterval = 500;
    unsigned long currentTime = millis();
    
    if((currentTime / blinkInterval) % 2 == 0) {
      // LED einschalten
      int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
      int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
      int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
      if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
      if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
      if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
      
      pixels.setPixelColor(alarmLedIndex, pixels.Color(_sr, _sg, _sb));
    } else {
      pixels.setPixelColor(alarmLedIndex, pixels.Color(0, 0, 0));
    }
    pixels.show();
  } else {
    pixels.setPixelColor(alarmLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
  }
}

// === ENDE WECKER FUNKTION ===


// === BENACHRICHTIGUNGS FUNKTION ===

// Funktion zur Prüfung und Steuerung von Benachrichtigungen
void CheckAndHandleNotification() {
  const int notificationLedIndex = 114;
  static int lastLoggedEnable = -1;
  static int lastLoggedArrived = -1;

  // Nur exakte 1 gilt als aktiv, alle anderen Werte sind 0.
  // Keine Rueckschreibungen in Parameter hier, damit sich Domaenen nicht
  // gegenseitig ueber Laufzeit-Nebeneffekte beeinflussen.
  int effectiveNotificationEnable = (Parameter.notificationEnable == 1) ? 1 : 0;
  int effectiveNewNotification = (Parameter.newNotification == 1) ? 1 : 0;

  bool isNotificationEnabled = (effectiveNotificationEnable == 1);
  bool hasNewNotification = (effectiveNewNotification == 1);

  if(logRelevantEvents == HIGH) {
    if(lastLoggedEnable == -1) {
      lastLoggedEnable = effectiveNotificationEnable;
    } else if(lastLoggedEnable == 0 && effectiveNotificationEnable == 1) {
      Serial.println("[NOTIFICATION] AKTIVIERT");
      lastLoggedEnable = effectiveNotificationEnable;
    } else if(lastLoggedEnable != effectiveNotificationEnable) {
      lastLoggedEnable = effectiveNotificationEnable;
    }

    int arrivedState = (isNotificationEnabled && hasNewNotification) ? 1 : 0;
    if(lastLoggedArrived == -1) {
      lastLoggedArrived = arrivedState;
    } else if(lastLoggedArrived == 0 && arrivedState == 1) {
      Serial.println("[NOTIFICATION] EINGEGANGEN");
      lastLoggedArrived = arrivedState;
    } else if(lastLoggedArrived == 1 && arrivedState == 0) {
      Serial.println("[NOTIFICATION] ZURUECKGESETZT");
      lastLoggedArrived = arrivedState;
    } else if(lastLoggedArrived != arrivedState) {
      lastLoggedArrived = arrivedState;
    }
  }

  // Harte Bedingung: Nur wenn beide Flags auf 1 stehen, darf die LED aktiv sein.
  // Kein Latch-Verhalten mehr, damit die LED nicht spaeter "von allein" auftaucht.
  if(!isNotificationEnabled) {
    if(debug == HIGH) {
      Serial.println("[NOTIFICATION] LED 114 aus (notificationEnable=0)");
    }
    pixels.setPixelColor(notificationLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
    return;
  }

  if(!hasNewNotification) {
    pixels.setPixelColor(notificationLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
    return;
  }

  // Bei Power-Off oder aktivem Nacht-Fenster LED ausblenden.
  bool isNightWindowActive = false;
  if(Parameter.EnableNightMode == 1) {
    int currentHour = aktstunde + utcx;
    if(currentHour >= 24) currentHour -= 24;
    int currentMinutes = currentHour * 60 + aktminute;
    int offMinutes = Parameter.displayOffStunden * 60 + Parameter.displayOffMinuten;
    int onMinutes = Parameter.displayOnStunden * 60 + Parameter.displayOnMinuten;

    if(offMinutes < onMinutes) {
      isNightWindowActive = (currentMinutes >= offMinutes && currentMinutes < onMinutes);
    } else {
      isNightWindowActive = (currentMinutes >= offMinutes || currentMinutes < onMinutes);
    }
  }

  bool notificationHidden = (Parameter.powerOn == 0 || powerInterruptActive || isNightWindowActive);

  if(notificationHidden) {
    pixels.setPixelColor(notificationLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
    return;
  }

  // Beide Flags sind 1 und Anzeige ist sichtbar -> blinken
  unsigned long blinkInterval = 500;
  unsigned long currentTime = millis();

  if((currentTime / blinkInterval) % 2 == 0) {
    int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
    int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
    int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
    if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
    if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
    if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;

    pixels.setPixelColor(notificationLedIndex, pixels.Color(_sr, _sg, _sb));
  } else {
    pixels.setPixelColor(notificationLedIndex, pixels.Color(0, 0, 0));
  }
  pixels.show();
}

void CheckAndHandleTimer() {
  static unsigned long lastDebugPrint = 0, timerStartMillis = 0, timerStartSeconds = 0,
                       timerDurationLatchedSeconds = 0;
  static bool timerLatched = false;
  const int timerLedIndex = SpecialCharAddr[2][0];
  bool shouldDebug = (debug == HIGH && millis() - lastDebugPrint > 5000);
  
  if(shouldDebug) {
    Serial.println("\n=== TIMER DEBUG ===");
    Serial.print("powerOn: "); Serial.println(Parameter.powerOn);
    Serial.print("powerInterruptActive: "); Serial.println(powerInterruptActive);
    Serial.print("timerEnable: "); Serial.println(Parameter.timerEnable);
    Serial.print("timerTriggered: "); Serial.println(timerTriggered);
    Serial.print("timerLatched: "); Serial.println(timerLatched);
    Serial.print("postCounter: "); Serial.println(parameterPostCounter);
    Serial.print("timerEnableArgPostCounter: "); Serial.println(timerEnableArgPostCounter);
    Serial.print("timerChangePostCounter: "); Serial.println(timerChangePostCounter);
    Serial.print("ledChangePostCounter: "); Serial.println(ledChangePostCounter);
    Serial.print("powerChangePostCounter: "); Serial.println(powerChangePostCounter);
    Serial.print("nightModeChangePostCounter: "); Serial.println(nightModeChangePostCounter);
    Serial.print("Start (ESP): ");
    Serial.print(timerStartSeconds / 3600); Serial.print(":");
    Serial.print((timerStartSeconds / 60) % 60); Serial.print(":");
    Serial.println(timerStartSeconds % 60);
    Serial.print("Dauer (App): ");
    Serial.print(Parameter.timerDurationStunden); Serial.print(":");
    Serial.print(Parameter.timerDurationMinuten); Serial.print(":");
    Serial.println(Parameter.timerDurationSekunden);
    Serial.print("Dauer (ESP): ");
    Serial.println(timerDurationLatchedSeconds);
    Serial.print("Start (App): ");
    Serial.print(Parameter.timerAusloesungStunden); Serial.print(":");
    Serial.print(Parameter.timerAusloesungMinuten); Serial.print(":");
    Serial.println(Parameter.timerAusloesungSekunden);
    Serial.print("Timer-LED Index: "); Serial.println(timerLedIndex);
    Serial.print("Jetzt: "); 
    Serial.print(mezaktstunde24); Serial.print(":");
    Serial.print(mezaktminute); Serial.print(":");
    Serial.println(mezaktsekunde);
  }
  
  // Aktuelle Zeit in Sekunden seit Mitternacht berechnen
  unsigned long currentTimeInSeconds = (unsigned long)mezaktstunde24 * 3600 + 
                                       (unsigned long)mezaktminute * 60 + 
                                       (unsigned long)mezaktsekunde;

  // Timer-Reset nur bei eindeutigem Reset-Signal aus der App:
  // timerEnable=0 UND Dauer=0:0:0 (Reset-Button-Verhalten).
  // Zusätzlich darf derselbe POST keine fachfremden Änderungen enthalten,
  // damit Benachrichtigungs-/Nachtmodus-/Farb-POSTs den Timer nicht beeinflussen.
  bool hasExplicitTimerResetPayload = (Parameter.timerDurationStunden == 0 &&
                                       Parameter.timerDurationMinuten == 0 &&
                                       Parameter.timerDurationSekunden == 0);
  unsigned long currentPost = parameterPostCounter;
  bool timerChangedThisPost = (timerChangePostCounter == currentPost);
  bool nonTimerChangedThisPost = (ledChangePostCounter == currentPost) ||
                                 (powerChangePostCounter == currentPost) ||
                                 (nightModeChangePostCounter == currentPost) ||
                                 (notificationChangePostCounter == currentPost) ||
                                 (alarmChangePostCounter == currentPost);
  bool hasTimerOnlyChangePost = timerChangedThisPost && !nonTimerChangedThisPost;
  bool timerResetRequested = (Parameter.timerEnable == 0) &&
                             hasExplicitTimerResetPayload &&
                             hasTimerOnlyChangePost &&
                             (timerLatched || timerTriggered);

  if(timerResetRequested) {
    if(shouldDebug) Serial.println("-> Timer Reset-Signal von App");
    if(logRelevantEvents == HIGH) {
      Serial.print("[TIMER] ZURUECKGESETZT ");
      Serial.print(mezaktstunde24); Serial.print(":");
      Serial.print(mezaktminute); Serial.print(":");
      Serial.println(mezaktsekunde);
    }
    timerTriggered = false;
    timerLatched = false;
    timerStartMillis = 0;
    timerStartSeconds = 0;
    timerDurationLatchedSeconds = 0;
    pixels.setPixelColor(timerLedIndex, pixels.Color(0, 0, 0));
    if(shouldDebug) lastDebugPrint = millis();
    return;
  }

  // Wenn Power ausgeschaltet ist (powerOn == 0) oder der Power-Interrupt aktiv ist,
  // LED aus, aber Timer-Zustand behalten (Reset muss auch im OFF-Zustand funktionieren)
  if(Parameter.powerOn == 0 || powerInterruptActive) {
    if(shouldDebug) Serial.println("-> Power aus oder Interrupt aktiv");
    pixels.setPixelColor(timerLedIndex, pixels.Color(0, 0, 0));
    if(shouldDebug) lastDebugPrint = millis();
    return;
  }

  // Wenn Timer deaktiviert (timerEnable = 0)
  if(Parameter.timerEnable == 0) {
    if(!timerLatched) {
      if(shouldDebug) Serial.println("-> Timer deaktiviert");
      timerTriggered = false;
      pixels.setPixelColor(timerLedIndex, pixels.Color(0, 0, 0));
      if(shouldDebug) lastDebugPrint = millis();
      return;
    }
    // timerLatched == true: weiterlaufen lassen, auch wenn die App 0 sendet
    // (bis explizites Reset-Signal 0:0:0 kommt)
  }

  // Timer ist aktiviert (timerEnable = 1) oder laeuft bereits
  if(Parameter.timerEnable == 1 && !timerLatched) {
    unsigned long requestedDurationSeconds = (unsigned long)Parameter.timerDurationStunden * 3600 + 
                                             (unsigned long)Parameter.timerDurationMinuten * 60 + 
                                             (unsigned long)Parameter.timerDurationSekunden;
    if(requestedDurationSeconds > 0) {
      timerLatched = true;
      timerTriggered = false;
      // Startzeit aus lokaler ESP-Zeit setzen
      timerStartMillis = millis();
      timerStartSeconds = currentTimeInSeconds;
      timerDurationLatchedSeconds = requestedDurationSeconds;
      if(logRelevantEvents == HIGH) {
        Serial.print("[TIMER] LAEUFT ");
        Serial.print(mezaktstunde24); Serial.print(":");
        Serial.print(mezaktminute); Serial.print(":");
        Serial.print(mezaktsekunde);
        Serial.print(" | Dauer=");
        Serial.println(requestedDurationSeconds);
      }
    }
  }
  
  // Ausloesung pruefen
  unsigned long elapsedMilliseconds = millis() - timerStartMillis;
  unsigned long elapsedSeconds = elapsedMilliseconds / 1000;
  unsigned long durationSeconds = timerDurationLatchedSeconds;
  bool shouldTimerTrigger = (timerLatched && !timerTriggered && (elapsedSeconds >= durationSeconds));

  // Zeit bereits oben berechnet, nur noch Trigger durchführen falls erforderlich
  if(shouldTimerTrigger) {
    
    if(shouldDebug) Serial.println("-> ZEIT ERREICHT!");
    
    if(!timerTriggered) {
      timerTriggered = true;
      if(logRelevantEvents == HIGH) {
        Serial.print("[TIMER] AUSGELOEST ");
        Serial.print(mezaktstunde24);
        Serial.print(":");
        Serial.print(mezaktminute);
        Serial.print(":");
        Serial.println(mezaktsekunde);
      }
    }
  } else {
    if(shouldDebug) Serial.println("-> Zeit noch nicht erreicht");
  }
  
  // LED blinken wenn Timer ausgelöst wurde
  if(timerTriggered) {
    if(shouldDebug) Serial.println("-> LED sollte blinken...");
    
    unsigned long blinkInterval = 500;
    unsigned long currentTime = millis();
    
    if((currentTime / blinkInterval) % 2 == 0) {
      // LED einschalten
      int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
      int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
      int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
      if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
      if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
      if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
      
      if(shouldDebug) {
        Serial.print("-> LED AN: RGB(");
        Serial.print(_sr); Serial.print(",");
        Serial.print(_sg); Serial.print(",");
        Serial.print(_sb); Serial.println(")");
      }
      
      pixels.setPixelColor(timerLedIndex, pixels.Color(_sr, _sg, _sb));
    } else {
      if(shouldDebug) Serial.println("-> LED AUS");
      pixels.setPixelColor(timerLedIndex, pixels.Color(0, 0, 0));
    }
    pixels.show();
  } else {
    if(shouldDebug) Serial.println("-> Kein Timer, LED aus");
    // Kein Timer -> LED aus
    pixels.setPixelColor(timerLedIndex, pixels.Color(0, 0, 0));
    pixels.show();
  }
  
  if(shouldDebug) { Serial.println("===================\n"); lastDebugPrint = millis(); }
}

void setup() {
  pixels.setBrightness(BRIGHTNESS);
  pinMode(Pin, OUTPUT);

  for(i = ersteLED; i <= letzteLED; i++) {
    newletter[i] = 0;
    showletter[i] = 0;
    changeletter[i] = 2;
  }

  if(debug == HIGH || logRelevantEvents == HIGH) {
    Serial.begin(115200);
    delay(100);
    if(debug == HIGH) {
      Serial.println("\n========================================");
      Serial.println("WordClock ESP32 gestartet");
      Serial.println("========================================");
    }
  }

  //Leds initialisieren
  pixels.begin();
  pixels.clear();    // Alle LEDs löschen (vom vorigen Programm)
  pixels.show();     // Änderungen anwenden
  
  // Schneller Test: Alle LEDs für 2 Sekunden WEISS einschalten
  if(debug == HIGH) {
    Serial.println("[LED-INIT] Schnelltest: Alle LEDs WEISS für 2 Sekunden...");
  }
  for(int testLED = 0; testLED < Numbers; testLED++) {
    pixels.setPixelColor(testLED, pixels.Color(255, 255, 255));
  }
  pixels.show();
  delay(2000);
  
  // Dann wieder ausschalten
  pixels.clear();
  pixels.show();
  if(debug == HIGH) {
    Serial.println("[LED-INIT] Test abgeschlossen - LEDs aus");
  }
  
  // Zum Debuggen: EEPROM löschen (bei Bedarf kurz aktivieren)
  // ClearParameter();
  // delay(500);
  // Serial.println("[DEBUG] EEPROM gelöscht!");
  // Serial.println("========================================");


  //Paramater aus dem EEPROM lesen
  loadConfigData();
  if(debug == HIGH) {
    Serial.println("[DEBUG] Parameter geladen");
  }

  // TEMPORÄR: Nachtmodus deaktivieren zum Testen
  Parameter.EnableNightMode = 0;

  //Startwerte laden, falls ein Fehler im EEPROM vorliegt
  if(Parameter.ConfigSaved != 1){
    
    if(debug == HIGH) {
      Serial.println("========================================");
      Serial.println("EEPROM nicht initialisiert - setze Standardwerte");
      Serial.println("========================================");
    }
    
    //ALLE Parameter mit Standardwerten initialisieren
    Parameter.ConfigSaved = 1;
    
    // Power & Connection
    Parameter.powerOn = 1;
    Parameter.isConnected = 0;
    Parameter.LoginSaved = 0;
    strcpy(Parameter.ssid, "");
    strcpy(Parameter.password, "");
    
    // Visualisierung
    Parameter.brightness = 70.0;
    Parameter.colorRed = colorRed;
    Parameter.colorGreen = colorGreen;
    Parameter.colorBlue = colorBlue;
    
    // Automation
    Parameter.EnableNightMode = EnableNightMode;
    Parameter.displayOffStunden = TimeDisplayOff;
    Parameter.displayOffMinuten = 0;
    Parameter.displayOnStunden = TimeDisplayOn;
    Parameter.displayOnMinuten = 0;
    // Wecker
    Parameter.alarmEnable = 0; Parameter.alarmTimeStunden = 0; Parameter.alarmTimeMinuten = 0;
    // Timer
    Parameter.timerEnable = 0; Parameter.timerDurationStunden = 0; Parameter.timerDurationMinuten = 0;
    Parameter.timerDurationSekunden = 0; Parameter.timerAusloesungStunden = 0; 
    Parameter.timerAusloesungMinuten = 0; Parameter.timerAusloesungSekunden = 0;
    // Offline-Modus
    Parameter.offlineMode = 0; Parameter.aktstunde = 0; Parameter.aktminute = 0; Parameter.aktsekunde = 0;
    // Benachrichtigungen
    Parameter.notificationEnable = 0; Parameter.newNotification = 0;
    
    bool saved = saveConfigData();
    if(debug == HIGH) {
      Serial.print("Standardwerte gespeichert: ");
      Serial.println(saved ? "Erfolgreich" : "FEHLER!");
      Serial.println("========================================");
    }
  }


  // Sichtbarer LED-Starttest einmalig beim Boot (unabhängig vom WLAN-Pfad)
  // Nutzt die aktuellen Parameter-Farbwerte und zeigt alle LEDs kurz an.
  {
    int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
    int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
    int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
    if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
    if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
    if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;

    if(debug == HIGH) {
      Serial.println("========================================");
      Serial.println("[LED-TEST] Starte LED-Starttest...");
      Serial.print("[LED-TEST] RGB-Werte: (");
      Serial.print(_sr); Serial.print(", ");
      Serial.print(_sg); Serial.print(", ");
      Serial.print(_sb); Serial.println(")");
      Serial.println("[LED-TEST] Einblenden (nacheinander)...");
    }

    // Einblenden: LEDs nacheinander einschalten
    for(i = ersteLED; i <= letzteLED; i++) {
      pixels.setPixelColor(i, pixels.Color(_sr, _sg, _sb));
      pixels.show();
      delay(15);
    }
    
    if(debug == HIGH) {
      Serial.println("[LED-TEST] Alle LEDs leuchten - 250ms warten...");
    }
    delay(250);
    if(debug == HIGH) Serial.println("[LED-TEST] Ausblenden (nacheinander)...");
    
    for(i = letzteLED; i >= ersteLED; i--) {
      pixels.setPixelColor(i, pixels.Color(0, 0, 0));
      pixels.show();
      delay(15);
    }
    
    if(debug == HIGH) {
      Serial.println("[LED-TEST] LED-Test abgeschlossen!");
      Serial.println("========================================");
    }
  }

  if(debug == HIGH) Serial.println("[WIFI] Starte WLAN-Verbindungsversuch...");

  if(strlen(Parameter.ssid) == 0 || String(Parameter.ssid).equalsIgnoreCase("esp")) {
    if(debug == HIGH) Serial.println("[WIFI] Keine SSID gespeichert - starte Access Point direkt");
    NoWifi = HIGH;
    Parameter.offlineMode = 1; // AP-Modus: Offline-Modus aktivieren
    saveConfigData();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.begin(Parameter.ssid, Parameter.password);
    delay(3000);

    x = 0;
    do {
      if(x >= 8) {
        NoWifi = HIGH;
        break;
      }  
    
    //Start: Test alle LEDs bei Neustart der Uhr

    //Testdurchlauf => alle LEDs nacheinander einschalten
    for(i = ersteLED; i <= letzteLED; i++) {   
      int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
      int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
      int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
      if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
      if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
      if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
      pixels.setPixelColor(i, pixels.Color(_sr, _sg, _sb));
      pixels.show();
      delay(50);
    }

    delay(1000);
    
    //Testdurchlauf => alle LEDs umgekehrt ausschalten
    for(i = letzteLED; i >= ersteLED; i--) {
      pixels.setPixelColor(i, pixels.Color(0,0,0));
      pixels.show();
      delay(50);
    }

    //Ende: Test alle LEDs bei Neustart der Uhr
    
    //Anzahl der Durchläufe zählen
    x++;
    } while (WiFi.status() != WL_CONNECTED); // Verbindung erfolgreich? Status setzen und speichern
    delay(500);
    if (WiFi.status() == WL_CONNECTED)
    {
      NoWifi = LOW;
      Parameter.isConnected = 1;
      Parameter.offlineMode = 0;
      // WLAN verbunden: Offline-Modus deaktivieren
      saveConfigData();
      if (debug == HIGH)
      {
        Serial.print("[WIFI] Verbunden, IP: ");
        Serial.println(WiFi.localIP());
      }
      // =====================================
      // SOFORT ZEIT VOM NTP SERVER HOLEN
      // =====================================
      while (WiFi.localIP()[0] == 0)
      {
        delay(100);
      }
      delay(1500); // Kurze Wartezeit, um sicherzustellen, dass die Verbindung stabil ist
      WiFiUDP udp;
      udp.begin(123);
      do
      {
        sendTimeRequest();
        delay(1000);
        int packetSize = udp.parsePacket();
        if (packetSize >= NtpPaketSize)
        {
          udp.read(NtpPaketBuffer, NtpPaketSize);
          newsecsSince1900 = parseNtpResponse(NtpPaketBuffer);
        }
      } while (newsecsSince1900 == 0);
      udp.stop();

      lastmillisSecond = millis();
      datumJahr = calculateYear(newsecsSince1900);

      for (i = 1900; i < datumJahr; i++)
      {
        if (isLeapYear(i) == HIGH)
          newschaltTage++;
      }
    newschaltTage = newschaltTage - 1;
    
      udp.stop();
    }
    else
    {
      NoWifi = HIGH;
      Parameter.isConnected = 0;
      Parameter.offlineMode = 1; // WLAN fehlgeschlagen: Offline-Modus aktivieren
      saveConfigData();
    }
  }

  //Ende: Aufbau der WLAN-Verbindung



  //Kein WLAN gefunden
  //Access Point & Webserver starten
  if(NoWifi == HIGH){
    //Access Point aufbauen
    WiFi.mode(WIFI_AP);
    WiFi.setSleep(false); // Auch im AP-Modus Sleep deaktivieren
    WiFi.softAPConfig(IPAdress_AccessPoint, Gateway_AccessPoint, Subnetmask_AccessPoint);
    WiFi.softAP(SSID_AccessPoint, Password_AccessPoint);
    // AP-Modus: Offline-Modus aktivieren (Redundanz, falls oben nicht gesetzt)
    Parameter.offlineMode = 1;
    saveConfigData();

    //DNS Server starten
    DnsServer.setTTL(300);
    DnsServer.start(DNSPort, WebserverURL, IPAdress_AccessPoint);

    //Lokale Uhrzeit als Startzeit setzen
    aktstunde = localaktstunde;
    aktminute = localaktminute;
    aktsekunde = localaktsekunde;
    utcx = localutcx;
  } else {
    WiFiUDP udp;
    udp.begin(123);
    do {
      sendTimeRequest();
      delay(1000);
      int packetSize = udp.parsePacket();
      if(packetSize >= NtpPaketSize) {
        udp.read(NtpPaketBuffer, NtpPaketSize);
        newsecsSince1900 = parseNtpResponse(NtpPaketBuffer);
      }
    } while(newsecsSince1900 == 0);
    udp.stop();
    
    lastmillisSecond = millis();
    datumJahr = calculateYear(newsecsSince1900);

    for(i = 1900; i < datumJahr; i++) {
      if(isLeapYear(i) == HIGH) newschaltTage++;
    }
    newschaltTage = newschaltTage - 1;
  }

  Webserver.on("/", handleWebRequest);
  Webserver.on("/refresh", HTTP_POST, handleRefreshData);
  Webserver.on("/save", HTTP_POST, handleSaveConfig);
  Webserver.onNotFound(handle404Error);

  registerApiRoutes();  // API-Routen hinzufügen

  Webserver.begin();
  
  // Webserver-Einstellungen für bessere Stabilität
  // Keine Verzögerung bei TCP-Paketen für schnellere Antworten
  // Der ESP32 WebServer unterstützt diese Einstellungen nicht direkt,
  // aber wir können die Client-Handling-Strategie optimieren

  //mDNS starten (damit wordclock.local und www.wordclock.local funktioniert)
  if(!MDNS.begin("wordclock")) {
    if(debug == HIGH) {
      Serial.println("mDNS konnte nicht gestartet werden!");
    }
  } else {
    MDNS.addService("http", "tcp", HTTPPort);
    if(debug == HIGH) {
      Serial.println("mDNS gestartet: wordclock.local und www.wordclock.local");
    }
  }

  //Start: Farbwerte zum Dimmen der LED's berechnen

  fadevaluered = calculateRedFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
  fadevaluegreen = calculateGreenFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
  fadevalueblue = calculateBlueFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
   
  //Farbwerte um x Nachkommastellen verschieben
  for(i = 0; i <= 10; i++) {

    if(fadevaluered < 1.0 && fadevaluegreen < 1.0 && fadevalueblue < 1.0){
      break;
    }

    fadevaluered = fadevaluered / 10.0;
    fadevaluegreen = fadevaluegreen / 10.0;
    fadevalueblue = fadevalueblue / 10.0;

  }
  
  //Ende: Farbwerte zum Dimmen der LED's berechnen
  
  
  //Farbwerte übernehmen
  newredminus = Parameter.colorRed;
  newgreenminus = Parameter.colorGreen;
  newblueminus = Parameter.colorBlue;


  //Wort "ES" anzeigen
  setLedRange(0, EsIstAddr, newletter, 1);
  //Wort "IST" anzeigen
  setLedRange(1, EsIstAddr, newletter, 1);

  // Anfangszustand direkt anzeigen: newletter -> showletter kopieren und Farbe setzen
  for(i = ersteLED; i <= letzteLED; i++) {
    showletter[i] = newletter[i];
  }
  updateDisplayAfterConfigChange();
  
  //Debug: Verfügbare Zugriffs-URLs ausgeben
  if(debug == HIGH) {
    Serial.println();
    Serial.println("========================================");
    Serial.println("SETUP ABGESCHLOSSEN - Zugriffsinformationen:");
    Serial.println("========================================");
    if(NoWifi == HIGH) {
      Serial.println("Modus: Access Point");
      Serial.print("Verbinde dein Smartphone mit WLAN: ");
      Serial.println(SSID_AccessPoint);
      Serial.print("Passwort: ");
      Serial.println(Password_AccessPoint);
      Serial.println();
      Serial.println("Dann öffne in der Flutter-App:");
      Serial.print("  http://");
      Serial.println(IPAdress_AccessPoint);
      Serial.print("  http://");
      Serial.print(IPAdress_AccessPoint);
      Serial.println("/api/ping");
    } else {
      Serial.println("Modus: WLAN Client");
      Serial.print("Verbunden mit: ");
      Serial.println(WiFi.SSID());
      Serial.print("IP-Adresse: ");
      Serial.println(WiFi.localIP());
      Serial.println();
      Serial.println("Zugriff möglich über:");
      Serial.print("  http://");
      Serial.println(WiFi.localIP());
      Serial.println("  http://wordclock.local");
      Serial.println("  http://www.wordclock.local");
    }
    Serial.println("========================================");
    Serial.println();
  }
}


//LOOP
void loop() {
  
  //Start: Power-Interrupt Prüfung
  
  // Überprüfe ob powerOn == 0 (Interrupt sollte ausgelöst werden)
  if(Parameter.powerOn == 0) {
    if(!powerInterruptActive) {
      // Interrupt wird zum ersten Mal ausgelöst
      PowerInterruptHandler();
    }
  } else {
    // powerOn == 1 => Interrupt ist wieder deaktiviert
    if(powerInterruptActive) {
      powerInterruptActive = false;
      powerOffTriggered = false;
      
      if(debug == HIGH) {
        Serial.println("[INTERRUPT] Power-ON: Uhr reaktiviert!");
      }
    }
  }
  if(powerInterruptActive && powerOffTriggered) {
    TurnOffAllLeds();
    powerOffTriggered = false;
  }
  Webserver.handleClient();
  yield(); // Scheduler füttern
  if(NoWifi == HIGH){
    DnsServer.processNextRequest();
    yield();
  }

  //Ende: Webserver

  //Start: NTP-Anfrage
  
  //Zeitwerte bei jedem Stundenwechsel aktualisieren (nur im WLAN-Modus)
  if (mezaktstunde != oldmezstunde && newdisplay == LOW && NoWifi == LOW) {

    //Zeit für den nächsten Vergleich speichern
    oldmezstunde = mezaktstunde;

    //Zeitwerte vom NTP-Server anfragen
    WiFiUDP udp;
    udp.begin(123);
    sendTimeRequest();
    delay(1000);
    int packetSize = udp.parsePacket();
    if(packetSize >= NtpPaketSize){
      udp.read(NtpPaketBuffer, NtpPaketSize);
      newsecsSince1900 = parseNtpResponse(NtpPaketBuffer);
    }
    udp.stop();
      
  }

  //Ende: NTP-Anfrage
  


  //Start: Datum und Uhrzeit ermitteln
  
  //Kontrolle ob eine Änderung bei dem Zeitstempel stattgefunden hat
  if(newsecsSince1900 > oldsecsSince1900) {
    
    //Änderung abspeichern für den nächsten Vergleich
    oldsecsSince1900 = newsecsSince1900;
    
    //Tage seit dem 1. Januar 1900; 00:00:00 Uhr
    newtageSeit1900 = newsecsSince1900 / secondperday;
    

    //Start: Datum ermitteln

    //Kontrolle ob eine Änderung bei den Tagen seit dem 1. Januar 1900 stattgefunden hat
    if(newtageSeit1900 > oldtageSeit1900) {

      //Änderung abspeichern für den nächsten Vergleich
      oldtageSeit1900 = newtageSeit1900;


      //Aufruf der Funktion zur Berechnung des Wochentages
      wochenTag = calculateWeekday(newtageSeit1900);


      //Berechnug der Jahreszahl
      datumJahr = ((newtageSeit1900 - newschaltTage) / 365.002f) + 1900;
      

      //Aufruf der Funktion zur Erkennung ob ein Schaltjahr vorliegt
      schaltJahr = isLeapYear(datumJahr);
      

      //Funktion fürs Schaltjahr
      if(schaltJahr == HIGH) {

        tageImMonat[2] = 29;


        //Anzahl der Schalttage seit dem 1. Januar 1900 !ERST! am Ende des jeweiligen Schaltjahres hochzählen
        //Sonderfall: Zur Berechnung des 366. Tages wird der "alte" Wert der Schalttage benötigt, die Berechnung
        //            der Jahreszahl am 366. Tag muss aber mit dem neuen Wert durchgeführt werden

        //Berechnung der Anzahl der Schalttage seit dem 1. Januar 1900
        if(datumMonat == 12 && datumTag == 30) {

          oldschaltTage = newschaltTage;

          newschaltTage = newschaltTage + 1;
        
          sonderFall366 = HIGH;
        }
      }

      else {
        tageImMonat[2] = 28;
      }


      //Berechnung der wieviele Tag im Jahr 
      //Sonderfall: Die Berechnung des 366. Tages im Schaltjahr muss mit dem "alten" Wert der Schalttage (seit 1900) berechnet werden
      if(sonderFall366 == HIGH) {

        tagNummer = (newtageSeit1900 - ((datumJahr - 1900) * 365) - oldschaltTage);

        sonderFall366 = LOW;
      }

      //Ansonsten muss mit dem aktuellen Wert der Schalttage (seit 1900) gerechnet werden
      else {      
        tagNummer = (newtageSeit1900 - ((datumJahr - 1900) * 365) - newschaltTage);
      }

      //Aufruf der Funktion zur Berechnung des Monates
      datumMonat = getMonthFromDay(tagNummer, schaltJahr);

      datumTag = 0;

      //Berechnung der bereits vergangenen Tagen im Jahr
      for(i = 0; i < datumMonat; i++) {      
        datumTag = datumTag + tageImMonat[i];
      }

      //Tag-Nummer minus bereits vergangener Tage im Jahr = aktueller Tag
      datumTag = tagNummer - datumTag;
      
    }

    //Ende: Datum ermitteln

    

    //Start: Sommer-/ Winterzeit einstellen
    
    //am letzten Sonntag im März (03) wird von UTC+1 auf UTC+2 umgestellt; 02:00 -> 03:00
    //am letzten Sonntag im Oktober (10) wird von UTC+2 auf UTC+1 umgestellt; 03:00 -> 02:00

    //Aufruf jeden Sonntag im März
    if(datumMonat == 3 && wochenTag == 7) {

      //Letzter Sonntag im März
      if((tageImMonat[3] - datumTag) < 7) {
        
        //Umstellung auf Sommerzeit UTC+2
        utcx = 2;
      }
    }

    //Aufruf jeden Sonntag im Oktober
    if(datumMonat == 10 && wochenTag == 7) {

      //Letzter Sonntag im Oktober
      if((tageImMonat[10] - datumTag) < 7) {
        
        //Umstellung auf Winterzeit UTC+1
        utcx = 1;
      }
    }

    //Sommer-/Winterzeit bei Neustart bestimmen
    if(utcx == 0){

      //Neustart im Monat März
      if(datumMonat == 3){

        //Neustart in der letzten Woche im März
        if((tageImMonat[3] - datumTag) < 7){

          //Beispiel Jahr 2020: März 31 Tage; Neustart 26. März 2020 (Donnerstag = Wochentag = 4); 5 Tage Rest; Letzter Sonntag 29. März 2020
          //Berechnung: 31 - 26 = 5; 5 + 4 = 9;
          //Ergebnis: Letzter Tag im März ist ein Dienstag. Es folgt noch ein weiterer Sonntag im Oktober => Winterzeit einstellen
          
          //Beispiel Jahr 2021: März 31 Tage; Neustart 30. März 2021 (Dienstag = Wochentag = 2); 1 Tage Rest; Letzter Sonntag 28. März 2021
          //Berechnung: 31 - 30 = 1; 1 + 2 = 3;
          //Ergebnis: Letzter Tag im März ist ein Mittwoch. Umstellung auf Sommerzeit bereits erfolgt => Sommerzeit einstellen

          //Es folgt innerhalb der letzten Woche im März noch ein weiterer Sonntag => Winterzeit einstellen
          if(((tageImMonat[3] - datumTag) + wochenTag) >= 7){
            utcx = 1;
          }

          //Letzter Sonntag im März bereits vergangen => Sommerzeit einstellen
          else{
            utcx = 2;
          }
        }

        //Neustart in den ersten drei Wochen im März => Winterzeit einstellen
        else{
          utcx = 1;
        }
      }

      //Neustart im Monat Oktober
      if(datumMonat == 10){

        //Neustart in der letzten Woche im Oktober
        if((tageImMonat[10] - datumTag) < 7){

          //Beispiel Jahr 2020: Oktober 31 Tage; Neustart 26. Oktober 2020 (Montag = Wochentag = 1); 5 Tage Rest; Letzter Sonntag 25. Oktober 2020
          //Berechnung: 31 - 26 = 5; 5 + 1 = 6;
          //Ergebnis: Letzter Tag im Oktober ist ein Samstag. Umstellung auf Winterzeit bereits erfolgt => Winterzeit einstellen
          
          //Beispiel Jahr 2021: Oktober 31 Tage; Neustart 26. Oktober 2021 (Dienstag = Wochentag = 2); 5 Tage Rest; Letzter Sonntag 31. Oktober 2021
          //Berechnung: 31 - 26 = 5; 5 + 2 = 7;
          //Ergebnis: Letzter Tag im Oktober ist ein Sonntag. Es folgt noch ein weiterer Sonntag im Oktober => Sommerzeit einstellen

          //Es folgt innerhalb der letzten Woche im Oktober noch ein weiterer Sonntag => Sommerzeit einstellen
          if(((tageImMonat[10] - datumTag) + wochenTag) >= 7){
            utcx = 2;
          }

          //Letzter Sonntag im Oktober bereits vergangen => Winterzeit einstellen
          else{
            utcx = 1;
          }
        }

        //Neustart in den ersten drei Wochen im Oktober => Sommerzeit einstellen
        else{
          utcx = 2;
        }
      }

      //Falls Neustart der Uhr innerhalb der Sommerzeit (Ausnahme März/Oktober)
      if(datumMonat > 3 && datumMonat < 10) {      
        utcx = 2;
      }

      //Falls Neustart der Uhr innerhalb der Winterzeit (Ausnahme März/Oktober)
      if(datumMonat < 3 || datumMonat > 10) {    
        utcx = 1;
      }        
    }

    //Ende: Sommer-/ Winterzeit einstellen
    


    //Start: Aktuelle Uhrzeit hh:mm:ss aus dem NTP-Paket ermitteln
    
    //Beispiel: Berechnung der aktuellen Stunde 
    //Sekunden seit dem 1. Januar 1900 (3812811794) / Sekunden pro Tag (86400) = 44129 volle Tage seit dem 1. Januar 1900
    //Tage seit dem 1. Januar (44129) * Sekunden pro Tag (86400) = 3812745600 Sekunden der vollen Tage seit dem 1. Januar 1900
    //Sekunden seit dem 1. Januar 1900 (3812811794) - Sekunden der vollen Tage (3812745600) = 66194 Sekunden am aktuellen Tag vergangen
    //Sekunden des aktuellen Tages (66194) / Sekunden pro Stunde (3600) = 18 Stunden am aktuellen Tag vergangen => Aktuelle Uhrzeit 18:mm:ss

    //Berechnung der aktuellen Stunde
    aktstunde = ((newsecsSince1900  % secondperday) / secondperhour);

    //Berechnung der aktuellen Minute
    aktminute = (newsecsSince1900 % secondperhour) / secondperminute;
    aktsekunde = (newsecsSince1900 % secondperminute);

    // Parameter-UTC-Zeiten synchronisieren (für App-Kompatibilität)
    Parameter.aktstunde = aktstunde;
    Parameter.aktminute = aktminute;
    Parameter.aktsekunde = aktsekunde;
  }

  if(millis() - lastmillisSecond > millisecondpersecond) {
    lastmillisdifferenz += (millis() - lastmillisSecond) - millisecondpersecond;
    if(lastmillisdifferenz > millisecondpersecond) { lastmillisdifferenz = 0; aktsekunde++; }
    lastmillisSecond = millis();
    aktsekunde++;
  }

  if(aktsekunde >= secondperminute) { aktsekunde = 0; aktminute++; }
  if(aktminute >= minuteperhour) { aktminute = 0;
    aktstunde++;

    //Wechsel von 24 Uhr zu 1 Uhr
    if(aktstunde == 25){
      aktstunde = 0;
    }

  }

  //Ende: Uhrzeit über den millis()-Timer berechnen



  //Start: Von UTC nach MEZ

  //Sekunden und Minuten unverändert von UTC übernehmen
  mezaktminute = aktminute;
  mezaktsekunde = aktsekunde;
  
  //Umrechnung von UTC nach MEZ mittels Zeitverschiebung
  mezaktstunde = aktstunde + utcx;

  // Echte lokale 24h-Zeit normalisieren und merken (für Alarm/Timer)
  if(mezaktstunde >= 24){
    mezaktstunde = mezaktstunde - 24;
  }
  mezaktstunde24 = mezaktstunde;

  // Hinweis: 24h-Wert erst NACH 24h-Normalisierung setzen (siehe unten)
  

  // Nach "Halb" Stundenzahl erhöhen (5-Minuten-Takt)
  // Beispiel: 16:25:00 => Fünf vor halb Fünf
  if(mezaktminute >= 25 && mezaktminute <= 59) {
    mezaktstunde = mezaktstunde + 1;
  }

  
  //Beispiel: UTC             = 22:15:00
  //          MEZ (Winter +1) = 23:15:00 => 23:15:00 => 11:15:00 => viertel nach Elf
  //          MEZ (Sommer +2) = 24:15:00 => 00:15:00 => viertel nach Zwölf
  
  //Beispiel: UTC             = 23:15:00
  if(mezaktstunde >= 24) mezaktstunde -= 24;
  if(mezaktstunde >= 12) mezaktstunde -= 12;
  
  if(!powerInterruptActive && mezaktstunde != oldstunde) {

    //Stundenzahl für den nächsten Vergleich speichern
    oldstunde = mezaktstunde;

    //Adressbereich auf Null setzen
    clearLedRange(NumberOfHours, HourAddr, newletter);

    //Anzeige der Stunden
    setLedRange(mezaktstunde, HourAddr, newletter, 1);

  }

  //Ende: Stundenzahl ausgeben


  
  //Start: Minutenzahl ausgeben
  
  // Nur wenn Interrupt NICHT aktiv ist
  if(!powerInterruptActive && mezaktminute != oldminute && !lastFadeJustCompleted) {
    
    //Minutenzahl für den nächsten Vergleich speichern
    oldminute = mezaktminute;

    if(debug == HIGH) {
      Serial.print("[TIME] Minute gewechselt: ");
      Serial.print(mezaktstunde24);
      Serial.print(":");
      Serial.println(mezaktminute);
    }

    //Adressbereich auf Null setzen
    clearLedRange(NumberOfMinute, MinuteAddr, newletter);

    //Adressbereich auf Null setzen
    clearLedRange(NumberOfSpecialChar, ToPastAddr, newletter);

    //Adressbereich auf Null setzen
    clearLedRange(NumberOfSpecialChar, HalfFullHourAddr, newletter);
    

    // Zusatzminutenanzeige (+1 bis +4)
    pointer = mezaktminute % 5;

    // Immer zuerst alle Zusatzminuten löschen,
    // damit beim Wechsel von z.B. 4 auf 3 keine LED hängen bleibt.
    clearLedRange(NumberOfAddMinutes, AddMinutesAddr, newletter);

    for(i = 0; i < pointer; i++){
      setLedRange(i, AddMinutesAddr, newletter, 1);
    }
    

    //Pointer zurücksetzen
    pointer = 99;

    //TimeTable[60][4]
    //{0,0,0,0} = Minutenzahl, Pointer_MinuteAddr, Pointer_ToPastAddr, Pointer_HalfFullHourAddr
    //Wert '0' bedeutet, dass das Array übersprungen wird und die Adresse nicht angezeigt wird

    //Anzeige der Minuten
    for(i = 0; i <= 59; i++){

      //Aktuelle Minutenzahl mit der Zeittabelle vergleichen
      if(mezaktminute == TimeTable[i][0]){
        
        //MinuteAddr
        if(TimeTable[i][1] != 0){
          pointer = TimeTable[i][1] - 1;
          setLedRange(pointer, MinuteAddr, newletter, 1);
        }

        //ToPastAddr
        if(TimeTable[i][2] != 0){
          pointer = TimeTable[i][2] - 1;
          setLedRange(pointer, ToPastAddr, newletter, 1);
        }

        //HalfFullHourAddr
        if(TimeTable[i][3] != 0){
          pointer = TimeTable[i][3] - 1;
          setLedRange(pointer, HalfFullHourAddr, newletter, 1);
        }
        
        break;
        
      }  
    }
  }

  // Beispiel: ES IST FÜNF VOR EINS
  if (mezaktstunde == 1 && mezaktminute >= 5)
  {
    newletter[60] = 1; // "S" in "EINS" ausschalten
  }

  // Sonderfall: EIN UHR statt EINS UHR
  if (mezaktstunde == 1 && mezaktminute < 5)
  {
    newletter[60] = 0; // "S" in "EINS" ausschalten
  }

  //Ende: Minutenzahl ausgeben
  
  
  //Start: Altes Bild mit neuem Bild vergleichen

  // Lock-Flag zurücksetzen am Anfang des Vergleichs
  lastFadeJustCompleted = false;

  // Nur vergleichen wenn Interrupt NICHT aktiv ist
  if(!powerInterruptActive) {
    for(i = ersteLED; i <= letzteLED; i++){
      
      //showletter = 1; newletter = 0 => Wort ausschalten
      if(showletter[i] > newletter[i]){
        newdisplay = HIGH;
        changeletter[i] = 0;
      }
      
      //showletter = 0; newletter = 1 => Wort einschalten
      if(showletter[i] < newletter[i]){
        newdisplay = HIGH;
        changeletter[i] = 1;
      }
      
      if(showletter[i] == newletter[i]){
        changeletter[i] = 2;
      }
    }
  }

  //Ende: Altes Bild mit neuem Bild vergleichen
  
  

  //Start: LED-Display in einem definierten Zeitfenster ausschalten
  
  bool isNightWindowActive = false;
  if(Parameter.EnableNightMode == 1){
    // Aktuelle Zeit in Minuten seit Mitternacht umrechnen
    // WICHTIG: Nutze UTC Zeit (aktstunde/aktminute) statt Display-Zeit,
    // weil die App auch UTC-basierte Zeiten sendet!
    int currentHour = aktstunde + utcx;  // Lokale Zeit berechnen
    if(currentHour >= 24) currentHour -= 24;
    int currentMinutes = currentHour * 60 + aktminute;
    int offMinutes = Parameter.displayOffStunden * 60 + Parameter.displayOffMinuten;
    int onMinutes = Parameter.displayOnStunden * 60 + Parameter.displayOnMinuten;

    // Prüfe ob Display ausgeschaltet werden soll
    bool shouldBeOff = false;
    if(offMinutes < onMinutes){
      shouldBeOff = (currentMinutes >= offMinutes && currentMinutes < onMinutes);
    } else {
      shouldBeOff = (currentMinutes >= offMinutes || currentMinutes < onMinutes);
    }
    isNightWindowActive = shouldBeOff;

    if(shouldBeOff){ 
      bool anyLetterCurrentlyVisible = false;
      for(i = ersteLED; i <= letzteLED; i++){
        //Angezeigte Wörter im ersten Aufruf ausschalten
        if(setDisplayOff == LOW){
          if(showletter[i] == 1){
            anyLetterCurrentlyVisible = true;
            changeletter[i] = 0;
            newdisplay = HIGH;
          }
        }
        //Display im Zeitfenster ausgeschaltet lassen
        else{
          changeletter[i] = 2;
          showletter[i] = 0;
          newdisplay = LOW;
        }        
      }

      // Falls bereits alles dunkel ist, sofort OFF-Zustand verriegeln
      // (kein unnötiges An-/Aus-Faden beim Eintritt ins Nachtfenster).
      if(setDisplayOff == LOW && !anyLetterCurrentlyVisible) {
        setDisplayOff = HIGH;
        newdisplay = LOW;
      }

      // Safety-Net: Wenn das Nachtfenster aktiv ist, muessen alle Uhrzeit-LEDs
      // (inkl. +1..+4 Zusatzminuten) garantiert aus sein.
      if(setDisplayOff == HIGH && !nightClockLedsForcedOff) {
        int lastClockLed = (Numbers > 114) ? 113 : letzteLED;
        for(i = ersteLED; i <= lastClockLed; i++) {
          pixels.setPixelColor(i, pixels.Color(0, 0, 0));
        }
        pixels.show();
        nightClockLedsForcedOff = true;
      }
    } else {
      // Zeitfenster vorbei: Display wieder einschalten
      if(setDisplayOff == HIGH && Parameter.powerOn == 1 && !powerInterruptActive) {
        // Flag zurücksetzen und Display neu berechnen lassen
        setDisplayOff = LOW;
        newdisplay = HIGH;
        
        if(debug == HIGH) {
          Serial.println("[NIGHTMODE] Display wieder EINGESCHALTET!");
        }
      }
      nightClockLedsForcedOff = false;
    }
  }

  else {
    setDisplayOff = LOW;
    nightClockLedsForcedOff = false;
  }

  //Ende: LED-Display in einem definierten Zeitfenster ausschalten



  //Start: Ausgabe des Bildes

  if(Parameter.powerOn == 1 && !powerInterruptActive && newdisplay == HIGH) {

    //Farbwerte in dem eingestellten Intervall dimmen
    if (millis() - lastmillisFade > IntervallFade) {

      //Systemzeit speichern für den nächsten Vergleich
      lastmillisFade = millis();

      //Farbwerte reduzieren "herunterdimmen"     
      if(newredminus > 0.0){
        newredminus = newredminus - (fadevaluered * 16.0);
        if(newredminus <= 0.0){
          newredminus = 0.0;
          newgreenminus = 0.0;
          newblueminus = 0.0;
        }
      }

      //Farbwerte reduzieren "herunterdimmen"   
      if(newgreenminus > 0.0){
        newgreenminus = newgreenminus - (fadevaluegreen * 16.0);
        if(newgreenminus <= 0.0){
          newredminus = 0.0;
          newgreenminus = 0.0;
          newblueminus = 0.0;
        }
      }

      //Farbwerte reduzieren "herunterdimmen"   
      if(newblueminus > 0.0){
        newblueminus = newblueminus - (fadevalueblue * 16.0);
        if(newblueminus <= 0.0){
          newredminus = 0.0;
          newgreenminus = 0.0;
          newblueminus = 0.0;
        }
      }

      //Farbwerte erhöhen "hochdimmen"     
      if(newredplus < Parameter.colorRed){
        newredplus = newredplus + (fadevaluered * 16.0);
        if(newredplus >= Parameter.colorRed){
          newredplus = Parameter.colorRed;
          newgreenplus = Parameter.colorGreen; 
          newblueplus = Parameter.colorBlue;                
        }
      }

      //Farbwerte erhöhen "hochdimmen"
      if(newgreenplus < Parameter.colorGreen){
        newgreenplus = newgreenplus + (fadevaluegreen * 16.0);
        if(newgreenplus >= Parameter.colorGreen){
          newredplus = Parameter.colorRed;
          newgreenplus = Parameter.colorGreen; 
          newblueplus = Parameter.colorBlue;                   
        }
      }

      //Farbwerte erhöhen "hochdimmen"
      if(newblueplus < Parameter.colorBlue){
        newblueplus = newblueplus + (fadevalueblue * 16.0);
        if(newblueplus >= Parameter.colorBlue){ 
          newredplus = Parameter.colorRed;
          newgreenplus = Parameter.colorGreen; 
          newblueplus = Parameter.colorBlue;                 
        }
      }

      //Neue Farbwerte an die LED's übermitteln
      for(i = ersteLED; i <= letzteLED; i++){

        red = newredminus;
        green = newgreenminus;
        blue = newblueminus;

        if(changeletter[i] == 0){
          int _sr = (int)(red   * Parameter.brightness / 100.0 + 0.5);
          int _sg = (int)(green * Parameter.brightness / 100.0 + 0.5);
          int _sb = (int)(blue  * Parameter.brightness / 100.0 + 0.5);
          if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
          if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
          if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
          pixels.setPixelColor(i, pixels.Color(_sr,_sg,_sb)); 
        }

        red = newredplus;
        green = newgreenplus;
        blue = newblueplus;
        
        if(changeletter[i] == 1){
          int _sr = (int)(red   * Parameter.brightness / 100.0 + 0.5);
          int _sg = (int)(green * Parameter.brightness / 100.0 + 0.5);
          int _sb = (int)(blue  * Parameter.brightness / 100.0 + 0.5);
          if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
          if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
          if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
          pixels.setPixelColor(i, pixels.Color(_sr,_sg,_sb));
        } 
      }

      //LED's aktualisieren
      pixels.show();

    }

    
    //Bild wurde komplett aktualisiert
    if(newredminus <= 0.0 && newgreenminus <= 0.0 && newblueminus <= 0.0 && newredplus >= Parameter.colorRed && newgreenplus >= Parameter.colorGreen && newblueplus >= Parameter.colorBlue){
      
      //Arrays kopieren für den nächsten Vergleich
      for(i = ersteLED; i <= letzteLED; i++) {
        showletter[i] = newletter[i];  
      }
      

      //Start: Aktuelle Stromaufnahme ermitteln
      
      currentPerLed = 0;
      
      //Aktuelle Stromfaufnahme mittels RGB-Wert und Anzahl der aktiven LED's ermitteln
      //Die Stromaufnahme wird dabei nicht gemessen, sondern mit einem Faktor und der Anzahl der aktiven LED's berechnet
      for(i = ersteLED; i <= letzteLED; i++){
        
        if(showletter[i] == 1){
          currentPerLed = currentPerLed + round((float)(currentPerRgbValue * (red + green + blue)));
        }
        
      }
      
      //Ende: Aktuelle Stromaufnahme ermitteln


      //Aktualisierung des Bildes beenden
      newdisplay = LOW;
      setDisplayOff = isNightWindowActive ? HIGH : LOW;
      lastFadeJustCompleted = true;  // Lock setzen: verhindere sofort neue Fade


      //Farbwerte für die nächste Aktualisierung zurücksetzen    
      newredminus = Parameter.colorRed;
      newgreenminus = Parameter.colorGreen;
      newblueminus = Parameter.colorBlue;
      newredplus = 0.0;
      newgreenplus = 0.0;
      newblueplus = 0.0;
    }
      
  }

  //Wenn Display nicht gerade übergeblendet wird, aber showletter gesetzt ist -> LEDs halten
  if(Parameter.powerOn == 1 && !powerInterruptActive && newdisplay == LOW && setDisplayOff == LOW) {
    static unsigned long lastLedUpdate = 0;
    if (millis() - lastLedUpdate > 100) {  // Nur alle 100ms aktualisieren
      lastLedUpdate = millis();
      for(i = ersteLED; i <= letzteLED; i++) {
        if(showletter[i] == 1) {
          int _sr = (int)(Parameter.colorRed   * Parameter.brightness / 100.0 + 0.5);
          int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
          int _sb = (int)(Parameter.colorBlue  * Parameter.brightness / 100.0 + 0.5);
          if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
          if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
          if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
          pixels.setPixelColor(i, pixels.Color(_sr, _sg, _sb));
        } else {
          pixels.setPixelColor(i, pixels.Color(0, 0, 0));
        }
      }
      pixels.show();
    }
  }

  //Ende: Ausgabe des Bildes

  //Start: Wecker/Notification/Timer NACH Anzeige-Update
  // Damit die Status-LEDs nicht durch das Haupt-Rendering ueberschrieben werden.
  CheckAndHandleAlarm();
  CheckAndHandleNotification();
  CheckAndHandleTimer();
  // JEDE Funktion ruft ihre eigene pixels.show() auf (nicht zentral)
  // damit Änderungen sofort sichtbar sind und keine LED-Überschreibung passiert
  //Ende: Wecker/Notification/Timer


  
  //Start: Ausgabe fürs Debuging
  
  if(false && debug == HIGH && newdisplay == LOW) {

    if (millis() - lastmillisDebug > IntervallDebug) {
      
      //Systemzeit speichern für den nächsten Vergleich
      lastmillisDebug = millis();
      
      Serial.print("SSID: ");
      Serial.println(Parameter.ssid);
      
      Serial.print("Passwort: ");
      Serial.println(Parameter.password);

      Serial.print("IP-Adresse: ");
      Serial.println(WiFi.localIP());

      Serial.print("WLAN Daten gespeichert: ");
      Serial.println(Parameter.LoginSaved);

      Serial.print("Parameter gespeichert: ");
      Serial.println(Parameter.ConfigSaved);

      Serial.print("NTP-Paket: ");
      Serial.println(newsecsSince1900);

      Serial.print("Zeitdifferenz: ");
      Serial.print(lastmillisdifferenz);
      Serial.println("ms");

      Serial.print("Uhrzeit UTC: ");
      Serial.print(aktstunde);
      Serial.print(":");
      Serial.print(aktminute);
      Serial.print(":");
      Serial.println(aktsekunde);

      Serial.print("Zeitverschiebung: +");
      Serial.println(utcx);
 
      Serial.print("Uhrzeit MEZ: ");
      Serial.print(mezaktstunde24);
      Serial.print(":");
      Serial.print(mezaktminute);
      Serial.print(":");
      Serial.println(mezaktsekunde);

      Serial.print("Datum: ");
      Serial.print(datumTag);
      Serial.print(".");
      Serial.print(datumMonat);
      Serial.print(".");
      Serial.println(datumJahr);

      Serial.print("Wochentag: ");
      Serial.println(wochenTag);

      Serial.print("Schaltjahr: ");
      Serial.println(schaltJahr);

      Serial.print("Anzahl Schalttage: ");
      Serial.println(newschaltTage);

      Serial.print("Nachtmodus aktiv: ");
      Serial.println(Parameter.EnableNightMode);

      Serial.print("Display ausschalten um: ");
      Serial.print(Parameter.displayOffStunden);
      Serial.println(" Uhr");

      Serial.print("Display einschalten um: ");
      Serial.print(Parameter.displayOnStunden);
      Serial.println(" Uhr");     

      Serial.print("RGB-Farbwert Rot: "); Serial.println(Parameter.colorRed);
      Serial.print("RGB-Farbwert Grün: "); Serial.println(Parameter.colorGreen);
      Serial.print("RGB-Farbwert Blau: "); Serial.println(Parameter.colorBlue);
      Serial.print("Faktor Dimmen Rot: "); Serial.println(fadevaluered);
      Serial.print("Faktor Dimmen Grün: "); Serial.println(fadevaluegreen);
      Serial.print("Faktor Dimmen Blau: "); Serial.println(fadevalueblue);
      Serial.print("Stromaufnahme: "); Serial.println(String(currentPerLed) + "mA");
      Serial.print("Helligkeit: "); Serial.println(String(Parameter.brightness) + "%");
      Serial.print("Power On: "); Serial.println(Parameter.powerOn);
      Serial.print("Wecker aktiviert: "); Serial.println(Parameter.alarmEnable);
      Serial.print("Wecker Zeit: "); Serial.println(String(Parameter.alarmTimeStunden) + ":" + String(Parameter.alarmTimeMinuten));
      Serial.print("Timer aktiviert: "); Serial.println(Parameter.timerEnable);
      Serial.print("Timer Dauer: "); Serial.println(String(Parameter.timerDurationStunden) + ":" + String(Parameter.timerDurationMinuten) + ":" + String(Parameter.timerDurationSekunden));
      Serial.print("Offline-Modus: "); Serial.println(Parameter.offlineMode);

      Serial.print("Offline-Zeit: ");
      Serial.print(Parameter.aktstunde);
      Serial.print(":");
      Serial.print(Parameter.aktminute);
      Serial.print(":");
      Serial.println(Parameter.aktsekunde);

      Serial.print("Benachrichtigungen aktiviert: ");
      Serial.println(Parameter.notificationEnable);

      Serial.print("Neue Benachrichtigung: ");
      Serial.println(Parameter.newNotification);

      Serial.println("========================================");
      Serial.println();
      
    }  
  }

  //Ende: Ausgabe fürs Debuging
  
  
}


//****************************** Eigene Funktionen ******************************


//Daten aus dem EEPROM lesen
void loadConfigData(){
  EEPROM.begin(sizeof(Parameter));
  EEPROM.get(0,Parameter);
  EEPROM.end();
}



//Daten im EEPROM speichern
bool saveConfigData(){
  bool RetVal = LOW;
  EEPROM.begin(sizeof(Parameter));
  yield(); // Watchdog + andere Tasks füttern
  EEPROM.put(0,Parameter);
  yield(); // Watchdog + andere Tasks füttern
  RetVal = EEPROM.commit();
  yield(); // Watchdog + andere Tasks füttern
  EEPROM.end();
  return RetVal;
}



//Daten im EEPROm löschen
void resetConfigData(){
  int count = 0;
  EEPROM.begin(sizeof(Parameter));
  for(count = 0; count < sizeof(Parameter); count++) {
    EEPROM.write(count, 0);
  }
  EEPROM.end();
}



//Adressbereich zurücksetzen
void clearLedRange(int ArraySize, const int Addr[][2], unsigned int *Array){

  int c1 = 0;
  int c2 = 0;
  
  //Array durchlaufen
  for(c1 = 0; c1 <= ArraySize - 1; c1++) {

    //Bereich auf Null setzen
    for(c2 = Addr[c1][0]; c2 <= Addr[c1][1]; c2++) {
      Array[c2] = 0;
    }
  }
}



//Adressbereich beschreiben
void setLedRange(int Pointer, const int Addr[][2], unsigned int *Array, int Value){

  int c1 = 0;

  //Array-Bereich beschreiben
  for(c1 = Addr[Pointer][0]; c1 <= Addr[Pointer][1]; c1++) {
    Array[c1] = Value;
  }
}



//Webserver
void handleWebRequest() {
  Webserver.send_P(HTTPRequest, "text/html", LoginHTML);
}



//Webserver
void handle404Error(){
  logInvalidRequest();
  Webserver.send(HTTPNotFound, "text/html", NotFoundHTML);
}



//Webserver 

/*/
void handleSaveConfig() {

  //Eingaben vom Webserver übernehmen
  Parameter.displayOffStunden = parseIntParameter("displayoff");
  Parameter.displayOnStunden = parseIntParameter("displayon");
  getParameterValue("ssid").toCharArray(Parameter.ssid, 40);
  getParameterValue("password").toCharArray(Parameter.password, 40);

  Parameter.EnableNightMode = (getParameterValue("enablenightmode") == "on") ? 1 : 0;
  Parameter.LoginSaved = 1;
  saveConfigData();
  Webserver.send(HTTPPost, "text/html", SavedHTML);
  
  if(debug == HIGH) Serial.println("========================================\nVerbinde mit neuem WLAN...\nSSID: " + String(Parameter.ssid));
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(500);
  WiFi.begin(Parameter.ssid, Parameter.password);
  
  int connectionAttempts = 0;
  while(WiFi.status() != WL_CONNECTED && connectionAttempts < 40) {
    delay(500);
    connectionAttempts++;
    if(debug == HIGH) Serial.print(".");
  }
  
  if(debug == HIGH) {
    Serial.println();
    if(WiFi.status() == WL_CONNECTED) {
      Serial.println("Erfolgreich verbunden!\nIP-Adresse: " + String(WiFi.localIP()));
      MDNS.end();
      if(MDNS.begin("wordclock")) {
        MDNS.addService("http", "tcp", HTTPPort);
        Serial.println("mDNS neu gestartet: wordclock.local und www.wordclock.local");
      }
    } else Serial.println("Verbindung fehlgeschlagen!");
    Serial.println("========================================");
  }
}
  /*/

void handleSaveConfig() {

  // Eingaben vom Webserver übernehmen
  Parameter.displayOffStunden = parseIntParameter("displayoff");
  Parameter.displayOnStunden = parseIntParameter("displayon");
  getParameterValue("ssid").toCharArray(Parameter.ssid, 40);
  getParameterValue("password").toCharArray(Parameter.password, 40);

  Parameter.EnableNightMode = (getParameterValue("enablenightmode") == "on") ? 1 : 0;
  Parameter.LoginSaved = 1;
  saveConfigData();
  
  // WICHTIG: Erst die Erfolgsmeldung an die App senden, bevor der ESP neu startet!
  Webserver.send(HTTPPost, "text/html", SavedHTML);
  
  if(debug == HIGH) {
    Serial.println("========================================");
    Serial.println("WLAN Daten gespeichert. Führe Neustart durch...");
    Serial.println("========================================");
  }
  
  // Kurz warten, damit die App/der Browser die HTML-Antwort sicher empfängt
  delay(1000); 
  
  // ESP sauber neu starten
  ESP.restart(); 
}

void handleRefreshData() {
  Parameter.colorRed = parseIntParameter("rgbred");
  Parameter.colorGreen = parseIntParameter("rgbgreen");
  Parameter.colorBlue = parseIntParameter("rgbblue");

  newredminus = Parameter.colorRed;
  newgreenminus = Parameter.colorGreen;
  newblueminus = Parameter.colorBlue;
  fadevaluered = calculateRedFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
  fadevaluegreen = calculateGreenFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
  fadevalueblue = calculateBlueFade(Parameter.colorRed,Parameter.colorGreen,Parameter.colorBlue);
  
  for(int count = 0; count <= 10; count++) {
    if(fadevaluered < 1.0 && fadevaluegreen < 1.0 && fadevalueblue < 1.0) break;
    fadevaluered /= 10.0; fadevaluegreen /= 10.0; fadevalueblue /= 10.0;
  }

  int _sr = (int)(Parameter.colorRed * Parameter.brightness / 100.0 + 0.5);
  int _sg = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
  int _sb = (int)(Parameter.colorBlue * Parameter.brightness / 100.0 + 0.5);
  if(_sr < 0) _sr = 0; if(_sr > 255) _sr = 255;
  if(_sg < 0) _sg = 0; if(_sg > 255) _sg = 255;
  if(_sb < 0) _sb = 0; if(_sb > 255) _sb = 255;
  
  for(i = ersteLED; i <= letzteLED; i++) {
    if(showletter[i] == 1) pixels.setPixelColor(i, pixels.Color(_sr, _sg, _sb));
  }
  
  pixels.show();
  Webserver.sendHeader("Location", "/");
  Webserver.send(303, "text/plain", "");
}

int parseIntParameter(String ID) {
  return (Webserver.hasArg(ID)) ? Webserver.arg(ID).toInt() : 0;
}

String getParameterValue(String ID) {
  return (Webserver.hasArg(ID)) ? Webserver.arg(ID) : "0";
}



//Funktion Dimmwerte Rot berechnen
float calculateRedFade(int Red, int Green, int Blue){
  float Value = 1.0;
  
  if(Red == 0){
    Value = 0.0;
    return Value;
  }

  //Ab hier hat Rot einen Wert

  //Drei Werte vorhanden
  if(Green > 0 && Blue > 0){
    if(Green <= Red && Green <= Blue){
      Value = (float)Red / Green;
    }
    if(Blue <= Red && Blue <= Green){
      Value = (float)Red / Blue;
    }
    return Value; 
  }

  //Ab hier haben entweder Grün oder Blau eine Null oder Beide

  //Rot und Grün mit Werten; Blau muss Null sein
  if(Green > 0 && Green < Red){
    Value = (float)Red / Green;
    return Value; 
  }

  //Ab hier hat Grün eine Null und Blau fraglich

  //Rot und Blau
  if(Blue > 0 && Blue < Red){
    Value = (float)Red / Blue;
    return Value; 
  }

  //Ab hier nur Rot vorhanden oder Rot ist kleinster Wert
  return Value; 
}



//Funktion Dimmwerte Grün berechnen
float calculateGreenFade(int Red, int Green, int Blue){
  float Value = 1.0;
  
  if(Green == 0){
    Value = 0.0;
    return Value;
  }

  //Ab hier hat Grün einen Wert

  //Drei Werte vorhanden
  if(Red > 0 && Blue > 0){
    if(Red <= Green && Red <= Blue){
      Value = (float)Green / Red;
    }
    if(Blue <= Green && Blue <= Red){
      Value = (float)Green / Blue;
    }
    return Value; 
  }

  //Ab hier haben entweder Rot oder Blau eine Null oder Beide

  //Grün und Rot mit Werten; Blau muss Null sein
  if(Red > 0 && Red < Green){
    Value = (float)Green / Red;
    return Value; 
  }

  //Ab hier hat Rot eine Null und Blau fraglich

  //Grün und Blau
  if(Blue > 0 && Blue < Green){
    Value = (float)Green / Blue;
    return Value; 
  }

  //Ab hier nur Grün vorhanden oder Grün ist kleinster Wert
  return Value;
}

float calculateBlueFade(int Red, int Green, int Blue){
  float Value = 1.0;
  if(Blue == 0) return 0.0;
  if(Red > 0 && Green > 0){
    if(Red <= Blue && Red <= Green) Value = (float)Blue / Red;
    if(Green <= Blue && Green <= Red) Value = (float)Blue / Green;
    return Value;
  }
  if(Red > 0 && Red < Blue) return (float)Blue / Red;
  if(Green > 0 && Green < Blue) return (float)Blue / Green;
  return Value;
}



//Funktion NTP-Daten abrufen
void sendTimeRequest() {
  //Verbindung zu einem NTP-Server aus dem Pool aufbauen
  WiFi.hostByName(NtpServerName, TimeServerIP);
  //NTP-Paket vorbereiten und senden
  transmitNtpPacket(TimeServerIP);
}



//Funktion NTP-Zeitstempel auslesen
long parseNtpResponse(byte NtpData[]){
  
  unsigned long NtpTimestamp = 0;
  
  //Der Zeitstempel befindet sich im Byte 40, 41, 42, 43
  //Zeitstempel aus den vier Bytes auslesen => Ergebnis: Sekunden seit dem 1. Januar 1900, 00:00:00 Uhr 
  NtpTimestamp = word(NtpData[40], NtpData[41]) << 16 | word(NtpData[42], NtpData[43]);
  return NtpTimestamp;
}



//Funktion zur Anfrage eines NTP-Paketes
void transmitNtpPacket(IPAddress& address) {
  memset(NtpPaketBuffer, 0, NtpPaketSize);
  
  //Erstes Byte
  //Leap Indicator: Bit 0, 1 => 11 => 3 => Schaltsekunde wird nicht synchronisiert
  //Version: Bit Bit 2, 3, 4 => 000 => 0 => Version xy?
  //Mode: Bit 5, 6, 7 => 111 => 7 => für den Privaten Gebrauch
  NtpPaketBuffer[0] = 0b11100011;
  
  //Zweites Byte
  //Stratum: Bit 0 - 7 => 00000000 => 0 => nicht angegeben
  NtpPaketBuffer[1] = 0;

  //Drittes Byte
  //Poll: Bit 0 - 7 => 00000110 => 6 => Abfrageintervall
  NtpPaketBuffer[2] = 6;

  //Viertes Byte
  //Precision: Bit 0 - 7 => 0xEC => Taktgenauigkeit
  NtpPaketBuffer[3] = 0xEC;

  //Die nächsten 8 Byte haben nur für Servernaachrichten eine Bedeutung
  //8 Bytes => 0

  NtpPaketBuffer[12]  = 49;
  NtpPaketBuffer[13]  = 0x4E;
  NtpPaketBuffer[14]  = 49;
  NtpPaketBuffer[15]  = 52;

  //NTP-Paket wird nun direkt in setup() versendet
  WiFiUDP tempUdp;
  tempUdp.begin(123);
  tempUdp.beginPacket(address, 123);
  tempUdp.write(NtpPaketBuffer, NtpPaketSize);
  tempUdp.endPacket();
  tempUdp.stop();
}



//Funktion zur Berechnung des Wochentages
//Montag = 1, Dienstag = 2, Mittwoch = 3, Donnerstag = 4, Freitag = 5, Samstag = 6, Sonntag = 7
unsigned int calculateWeekday(unsigned long tage1900) {
  unsigned int ergebnis = 1;
  for(int for_i = 0; for_i < tage1900; for_i++) {
    ergebnis = (ergebnis < 7) ? ergebnis + 1 : 1;
  }
  return ergebnis;
}

//Berechnung der Jahreszahl
unsigned int calculateYear(unsigned long sec1900) {
  unsigned int ergebnis = 1900, tageimjahr = 0, tage = 0, tage1900 = sec1900 / 86400;
  int for_i = 0;
  bool schaltjahr = LOW;

  for(for_i = 0; for_i < tage1900; for_i++){
    schaltjahr = isLeapYear(ergebnis);
    tageimjahr = schaltjahr ? 366 : 365;
    tage++;

    if(tage >= tageimjahr){
      ergebnis++;
      tage = 0;
    }
    
  }

  return ergebnis;
  
}



bool isLeapYear(unsigned int jahr) {
  bool ergebnis_jn = LOW;
  if((jahr % 4) == 0) {
    ergebnis_jn = HIGH;
    if((jahr % 100) == 0) {
      ergebnis_jn = LOW;
      if((jahr % 400) == 0) ergebnis_jn = HIGH;
    }
  } else ergebnis_jn = LOW;
  return ergebnis_jn;
}

//Berechnung des Monates
int getMonthFromDay(int tg_nr, bool schaltjn) {
  int monatMin[13] = {0, 1, 32, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};
  int monatMax[13] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365};
  int datum = 0;

  if(schaltjn == HIGH) {
    for(int y = 3; y < 13; y++) monatMin[y]++;
    for(int y = 2; y < 13; y++) monatMax[y]++;
  }

  for(int m = 1; m <= 12; m++) {
    if(tg_nr >= monatMin[m] && tg_nr <= monatMax[m]) return m;
  }
  return datum;
}


//LED-Anzeige nach Parameter-Änderung aktualisieren
void updateDisplayAfterConfigChange() {
  
  if(debug == HIGH) {
    Serial.println("[UPDATE] Aktualisiere LEDs mit neuen Parametern...");
    Serial.print("Parameter RGB: (");
    Serial.print(Parameter.colorRed);
    Serial.print(", ");
    Serial.print(Parameter.colorGreen);
    Serial.print(", ");
    Serial.print(Parameter.colorBlue);
    Serial.println(")");
  }
  
  //Fade-Werte neu berechnen
  fadevaluered = calculateRedFade(Parameter.colorRed, Parameter.colorGreen, Parameter.colorBlue);
  fadevaluegreen = calculateGreenFade(Parameter.colorRed, Parameter.colorGreen, Parameter.colorBlue);
  fadevalueblue = calculateBlueFade(Parameter.colorRed, Parameter.colorGreen, Parameter.colorBlue);
  
  if(debug == HIGH) Serial.println("Fade-Werte: (" + String(fadevaluered) + ", " + String(fadevaluegreen) + ", " + String(fadevalueblue) + ")");
  
  for(int count = 0; count <= 10; count++) {
    if(fadevaluered < 1.0 && fadevaluegreen < 1.0 && fadevalueblue < 1.0) break;
    fadevaluered /= 10.0; fadevaluegreen /= 10.0; fadevalueblue /= 10.0;
  }
  
  if(debug == HIGH) Serial.println("Fade nach Skalierung: (" + String(fadevaluered) + ", " + String(fadevaluegreen) + ", " + String(fadevalueblue) + ")");
  
  int activeLeds = 0;
  int scaledR = (int)(Parameter.colorRed * Parameter.brightness / 100.0 + 0.5);
  int scaledG = (int)(Parameter.colorGreen * Parameter.brightness / 100.0 + 0.5);
  int scaledB = (int)(Parameter.colorBlue * Parameter.brightness / 100.0 + 0.5);
  if(scaledR < 0) scaledR = 0; if(scaledR > 255) scaledR = 255;
  if(scaledG < 0) scaledG = 0; if(scaledG > 255) scaledG = 255;
  if(scaledB < 0) scaledB = 0; if(scaledB > 255) scaledB = 255;
  if(debug == HIGH) Serial.println("Helligkeit: " + String(Parameter.brightness, 2) + ", RGB: (" + String(scaledR) + ", " + String(scaledG) + ", " + String(scaledB) + ")");
  
  for(int i = ersteLED; i <= letzteLED; i++) {
    if(showletter[i] == 1) { pixels.setPixelColor(i, pixels.Color(scaledR, scaledG, scaledB)); activeLeds++; }
  }
  
  pixels.show();
  
  if(debug == HIGH) {
    Serial.println(activeLeds);
    Serial.println("LED-Farbe: RGB(" + String(Parameter.colorRed) + ", " + String(Parameter.colorGreen) + ", " + String(Parameter.colorBlue) + ")");
  }
  
  newredminus = Parameter.colorRed;
  newgreenminus = Parameter.colorGreen;
  newblueminus = Parameter.colorBlue;
  
  if(debug == HIGH) Serial.println("[UPDATE] LEDs aktualisiert!");
}