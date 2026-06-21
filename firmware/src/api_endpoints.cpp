#include "api_endpoints.h"

#include <WiFi.h>
#include <math.h>
#include <string.h>

// Zugriff auf aktuelle Zeitzonenverschiebung (MEZ/MESZ) aus main.cpp
extern unsigned int utcx;
extern unsigned int aktstunde;
extern unsigned int aktminute;
extern unsigned int aktsekunde;

// Zugriff auf POST-Counter aus main.cpp
extern volatile unsigned long parameterPostCounter;
extern volatile unsigned long ledChangePostCounter;
extern volatile unsigned long powerChangePostCounter;
extern volatile unsigned long timerChangePostCounter;
extern volatile unsigned long notificationChangePostCounter;
extern volatile unsigned long nightModeChangePostCounter;
extern volatile unsigned long alarmChangePostCounter;
extern volatile unsigned long timerEnableArgPostCounter;
extern volatile unsigned long alarmEnableArgPostCounter;

static const bool API_VERBOSE_LOGS = false;

// Diese Funktion sorgt dafür, dass andere Geräte (z.B. deine App im Browser oder auf dem Handy)
// überhaupt mit dem ESP kommunizieren dürfen. Das ist wegen der sogenannten CORS-Regeln nötig,
// die moderne Browser aus Sicherheitsgründen haben. Ohne diese Header würde der Browser die
// Kommunikation blockieren!
static void sendCorsHeaders() {
  // Erlaubt Anfragen von allen Ursprüngen (also egal, von welcher Adresse/Port die App kommt)
  Webserver.sendHeader("Access-Control-Allow-Origin", "*");
  // Erlaubt, dass die App z.B. JSON-Daten schicken darf (Content-Type Header)
  Webserver.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  // Erlaubt, dass die App GET-, POST- und OPTIONS-Anfragen machen darf
  Webserver.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  // Sagt dem Browser, dass die Verbindung nach der Antwort geschlossen wird (wichtig für ESP)
  Webserver.sendHeader("Connection", "close"); // Verhindert Keep-Alive-Probleme
  // Sorgt dafür, dass die Antwort nicht zwischengespeichert wird (immer aktuelle Daten)
  Webserver.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
}

// Diese Funktion beantwortet eine "Ping"-Anfrage von der App oder einem anderen Client.
// Das ist wie ein "Bist du da?"-Test: Die App schickt eine Anfrage und erwartet als Antwort "pong".
// So kann sie prüfen, ob der ESP erreichbar ist und korrekt funktioniert.
static void HandlerApiPing() {
  // Wenn das ausführliche Logging aktiviert ist, werden Infos zur Anfrage auf die serielle Konsole ausgegeben.
  if (API_VERBOSE_LOGS) {
    Serial.println("======================================");
    Serial.println("[API] PING REQUEST EMPFANGEN!"); // Zeigt an, dass ein Ping angekommen ist
    Serial.print("Client IP: ");
    Serial.println(Webserver.client().remoteIP()); // Zeigt die IP-Adresse des anfragenden Geräts
    Serial.print("URI: ");
    Serial.println(Webserver.uri()); // Zeigt die angeforderte Adresse
    Serial.println("======================================");
  }
  // Hängt die CORS-Header an, damit die App im Browser nicht blockiert wird
  sendCorsHeaders();
  // Schickt als Antwort den Text "pong" zurück und den Statuscode 200 (OK)
  Webserver.send(200, "text/plain", "pong");
  // Stellt sicher, dass alle Daten an den Client gesendet wurden
  Webserver.client().flush();
  // Kurze Pause, damit der Client die Antwort sicher bekommt
  delay(1);
  // Sorgt dafür, dass der ESP nicht vom Watchdog zurückgesetzt wird (besonders bei vielen Anfragen wichtig)
  yield(); // Watchdog und Scheduler füttern
}

// Diese Funktion sorgt dafür, dass ein Text (z.B. ein WLAN-Name oder Passwort)
// sicher in ein JSON-Dokument geschrieben werden kann.
// Sie ersetzt dabei Sonderzeichen, die in JSON Probleme machen würden,
// z.B. Anführungszeichen, Backslashes und Zeilenumbrüche.
// Beispiel: Aus dem Text "Hallo\Welt" wird "Hallo\\Welt" im JSON.
static String jsonEscape(const char* s) {
  String out; out.reserve(64); // Reserviert Speicher für das Ergebnis (optimiert Geschwindigkeit)
  if (!s) return out; // Falls der Eingabetext leer ist, gib leeren String zurück
  for (const char* p = s; *p; ++p) { // Gehe jedes Zeichen im Text einzeln durch
    char c = *p;
    // Wenn das Zeichen ein Backslash (\) oder ein Anführungszeichen (") ist,
    // dann hänge zuerst einen Backslash an (Escape-Zeichen), dann das Zeichen selbst
    if (c == '\\' || c == '\"') { out += '\\'; out += c; }
    // Wenn das Zeichen ein Zeilenumbruch ist, dann schreibe "\n" ins Ergebnis
    else if (c == '\n') { out += "\\n"; }
    // Alle anderen Zeichen werden einfach übernommen
    else { out += c; }
  }
  return out; // Gib den "sicheren" Text zurück
}

// Diese Funktion wandelt einen Text (String) flexibel in eine Zahl um.
// Sie erkennt dabei nicht nur "1" oder "0", sondern auch Begriffe wie "true", "on", "yes" (wird zu 1)
// und "false", "off", "no" (wird zu 0). Das macht die Kommunikation mit der App robuster,
// weil verschiedene Schreibweisen akzeptiert werden.
// Gibt true zurück, wenn die Umwandlung geklappt hat, sonst false.
static bool parseFlexibleInt(const String& raw, int& out) {
  String value = raw;
  value.trim(); // Entfernt Leerzeichen am Anfang und Ende
  if (value.length() == 0) {
    // Wenn der Text leer ist, kann keine Zahl erkannt werden
    return false;
  }

  // Prüft auf typische "Ja"-Werte (egal ob groß oder klein geschrieben)
  if (value.equalsIgnoreCase("true") || value.equalsIgnoreCase("on") || value.equalsIgnoreCase("yes")) {
    out = 1;
    return true;
  }
  // Prüft auf typische "Nein"-Werte
  if (value.equalsIgnoreCase("false") || value.equalsIgnoreCase("off") || value.equalsIgnoreCase("no")) {
    out = 0;
    return true;
  }

  // Prüft, ob der Text eine echte Zahl ist (z.B. "42", "-5")
  bool hasDigit = false;
  for (size_t i = 0; i < value.length(); ++i) {
    char c = value[i];
    // Das erste Zeichen darf ein Minus oder Plus sein (für negative/positive Zahlen)
    if (i == 0 && (c == '-' || c == '+')) {
      continue;
    }
    // Wenn ein Zeichen kein Ziffer ist, ist es keine gültige Zahl
    if (c < '0' || c > '9') {
      return false;
    }
    hasDigit = true;
  }

  if (!hasDigit) {
    // Es wurde keine Ziffer gefunden
    return false;
  }

  // Wandelt den Text in eine Zahl um (z.B. "42" -> 42)
  out = value.toInt();
  return true;
}

// Diese Funktion baut ein JSON-Objekt (als String), das alle aktuellen Einstellungen der WordClock enthält.
// Das JSON wird z.B. an die App geschickt, damit sie den aktuellen Zustand anzeigen kann.
// Jedes Feld steht für eine bestimmte Eigenschaft oder Funktion der Uhr.
static String buildParametersJson() {
  String j = "{";
  // Ob die Uhr eingeschaltet ist (1) oder aus (0)
  j += "\"powerOn\":" + String(Parameter.powerOn) + ",";
  // Ob die Uhr mit dem WLAN verbunden ist (1) oder nicht (0)
  j += "\"isConnected\":" + String(Parameter.isConnected) + ",";
  // Ob die WLAN-Daten gespeichert wurden (1) oder nicht (0)
  j += "\"LoginSaved\":" + String(Parameter.LoginSaved) + ",";
  // Der Name des WLANs (wird mit jsonEscape gesichert)
  j += "\"ssid\":\"" + jsonEscape(Parameter.ssid) + "\",";
  // Das WLAN-Passwort (ebenfalls gesichert)
  j += "\"password\":\"" + jsonEscape(Parameter.password) + "\",";
  // Die aktuelle Helligkeit der LEDs (z.B. 0.75 für 75%)
  j += "\"brightness\":" + String(Parameter.brightness, 2) + ",";
  // Die aktuelle Farbe der LEDs (Rot, Grün, Blau jeweils 0-255)
  j += "\"colorRed\":" + String(Parameter.colorRed) + ",";
  j += "\"colorGreen\":" + String(Parameter.colorGreen) + ",";
  j += "\"colorBlue\":" + String(Parameter.colorBlue) + ",";
  // Für ältere App-Versionen: Die Farbfelder nochmal unter anderem Namen
  j += "\"RGBValueRed\":" + String(Parameter.colorRed) + ",";
  j += "\"RGBValueGreen\":" + String(Parameter.colorGreen) + ",";
  j += "\"RGBValueBlue\":" + String(Parameter.colorBlue) + ",";
  // Ob der Nachtmodus aktiviert ist (1) oder nicht (0)
  j += "\"EnableNightMode\":" + String(Parameter.EnableNightMode) + ",";
  // Zeiten, wann das Display aus- und wieder eingeschaltet wird
  j += "\"displayOffStunden\":" + String(Parameter.displayOffStunden) + ",";
  j += "\"displayOffMinuten\":" + String(Parameter.displayOffMinuten) + ",";
  j += "\"displayOnStunden\":" + String(Parameter.displayOnStunden) + ",";
  j += "\"displayOnMinuten\":" + String(Parameter.displayOnMinuten) + ",";
  // Wecker: aktiviert und Uhrzeit
  j += "\"alarmEnable\":" + String(Parameter.alarmEnable) + ",";
  j += "\"alarmTimeStunden\":" + String(Parameter.alarmTimeStunden) + ",";
  j += "\"alarmTimeMinuten\":" + String(Parameter.alarmTimeMinuten) + ",";
  // Timer: aktiviert und Dauer/Auslösezeit
  j += "\"timerEnable\":" + String(Parameter.timerEnable) + ",";
  j += "\"timerDurationStunden\":" + String(Parameter.timerDurationStunden) + ",";
  j += "\"timerDurationMinuten\":" + String(Parameter.timerDurationMinuten) + ",";
  j += "\"timerDurationSekunden\":" + String(Parameter.timerDurationSekunden) + ",";
  j += "\"timerAusloesungStunden\":" + String(Parameter.timerAusloesungStunden) + ",";
  j += "\"timerAusloesungMinuten\":" + String(Parameter.timerAusloesungMinuten) + ",";
  j += "\"timerAusloesungSekunden\":" + String(Parameter.timerAusloesungSekunden) + ",";
  // Ob die Uhr im Offline-Modus läuft (kein WLAN)
  j += "\"offlineMode\":" + String(Parameter.offlineMode) + ",";
  // Die aktuelle Uhrzeit (Stunde, Minute, Sekunde) UTC
  j += "\"aktstunde\":" + String(aktstunde) + ",";
  j += "\"aktminute\":" + String(aktminute) + ",";
  j += "\"aktsekunde\":" + String(aktsekunde) + ",";
  // Für Kompatibilität: Uhrzeit nochmal als UTC-Felder
  j += "\"utcaktstunde\":" + String(Parameter.aktstunde) + ",";
  j += "\"utcaktminute\":" + String(Parameter.aktminute) + ",";
  j += "\"utcaktsekunde\":" + String(Parameter.aktsekunde) + ",";
  // Lokale Zeit (MEZ/MESZ)
  extern unsigned int mezaktstunde;
  extern unsigned int mezaktstunde24;
  extern unsigned int mezaktminute;
  extern unsigned int mezaktsekunde;
  j += "\"mezaktstunde\":" + String(mezaktstunde24) + ",";
  j += "\"mezaktminute\":" + String(mezaktminute) + ",";
  j += "\"mezaktsekunde\":" + String(mezaktsekunde) + ",";
  // Die aktuelle Zeitzonenverschiebung (z.B. 1 für MEZ, 2 für MESZ)
  j += "\"utcx\":" + String(utcx) + ",";

  // Debug: Zeitwerte ausgeben
  Serial.println("[API] Zeitwerte an App:");
  Serial.print("  UTC (aktstunde): "); Serial.print(aktstunde); Serial.print(":"); Serial.print(aktminute); Serial.print(":"); Serial.println(aktsekunde);
  Serial.print("  UTC (Parameter): "); Serial.print(Parameter.aktstunde); Serial.print(":"); Serial.print(Parameter.aktminute); Serial.print(":"); Serial.println(Parameter.aktsekunde);
  Serial.print("  MEZ (mezaktstunde24): "); Serial.print(mezaktstunde24); Serial.print(":"); Serial.print(mezaktminute); Serial.print(":"); Serial.println(mezaktsekunde);
  Serial.print("  utcx: "); Serial.println(utcx);
  // Ob Benachrichtigungen aktiviert sind und ob eine neue vorliegt
  j += "\"notificationEnable\":" + String(Parameter.notificationEnable) + ",";
  j += "\"newNotification\":" + String(Parameter.newNotification);
  j += "}";
  return j;
}

// Diese Funktion beantwortet Anfragen der App (oder eines anderen Clients),
// die den aktuellen Zustand der WordClock abfragen wollen.
// Sie wird z.B. aufgerufen, wenn die App die Seite lädt oder ein Refresh macht.
// Die Funktion sammelt alle aktuellen Einstellungen und Statuswerte,
// verpackt sie als JSON-Text und schickt sie als Antwort zurück.
// Dadurch weiß die App, wie die Uhr gerade eingestellt ist und kann alles korrekt anzeigen.
static void HandlerApiGetParameters() {
  // Wenn das ausführliche Logging aktiviert ist, werden hier Infos zur Anfrage ausgegeben.
  if (API_VERBOSE_LOGS) {
    Serial.println("======================================");
    Serial.println("[API] GET /api/parameters EMPFANGEN!"); // Zeigt an, dass eine Parameter-Abfrage angekommen ist
    Serial.print("Client IP: ");
    Serial.println(Webserver.client().remoteIP()); // Zeigt die IP-Adresse des anfragenden Geräts
    Serial.print("URI: ");
    Serial.println(Webserver.uri()); // Zeigt die angeforderte Adresse
    Serial.println("--------------------------------------");
  }

  // 1. CORS-Header anhängen, damit Browser-Apps überhaupt mit dem ESP kommunizieren dürfen.
  //    Ohne diese Header würde z.B. eine Flutter-Web-App im Browser blockiert werden.
  sendCorsHeaders();

  // 2. Die aktuelle Konfiguration und den Status der Uhr als JSON-Text zusammenbauen.
  //    Das passiert mit der Hilfsfunktion buildParametersJson().
  //    Das Ergebnis ist ein String wie z.B.:
  //    {"powerOn":1,"isConnected":1,"brightness":0.75,...}
  String json = buildParametersJson();

  // 3. Die JSON-Daten als HTTP-Antwort an die App schicken.
  //    Statuscode 200 bedeutet "OK", "application/json" gibt das Datenformat an.
  Webserver.send(200, "application/json", json);

  // 4. yield() sorgt dafür, dass der ESP-Controller nicht vom Watchdog zurückgesetzt wird.
  //    Das ist wichtig, falls viele Anfragen schnell hintereinander kommen.
  yield(); // Watchdog und Scheduler füttern

  // 5. (Optional) Wenn Logging aktiviert ist, werden die wichtigsten Parameter nochmal auf die serielle Konsole ausgegeben.
  if (API_VERBOSE_LOGS) {
    Serial.println("[API] GET Parameter-Summary:");
    Serial.print("  Brightness: "); Serial.println(Parameter.brightness, 2);
    Serial.print("  RGB: "); Serial.print(Parameter.colorRed); Serial.print(","); Serial.print(Parameter.colorGreen); Serial.print(","); Serial.println(Parameter.colorBlue);
    Serial.print("  SSID: "); Serial.println(Parameter.ssid);
  }

  // 6. (Optional) Auch die Größe der gesendeten Daten wird ausgegeben, um zu sehen, wie "groß" die Antwort ist.
  if (API_VERBOSE_LOGS) {
    Serial.print("Daten-Größe gesendet: ");
    Serial.print(json.length());
    Serial.println(" bytes");
    Serial.println("[API] Antwort erfolgreich gesendet");
    Serial.println("======================================");
    Serial.println();
  }

  // 7. Sicherstellen, dass wirklich alle Daten an den Client übertragen wurden.
  Webserver.client().flush(); // Schiebt alle noch ausstehenden Bytes raus

  // 8. Kurze Pause, damit der Client (z.B. die App) die Antwort sicher empfangen kann.
  delay(1); // 1 Millisekunde warten
}

// Diese Hilfsfunktion prüft, ob ein bestimmter Parameter (z.B. "powerOn")
// in der HTTP-Anfrage der App enthalten ist. Falls ja, wird der Wert aus der Anfrage
// ausgelesen, flexibel in eine Zahl umgewandelt (z.B. auch "true", "on", "1" → 1)
// und in die übergebene Variable (ref) geschrieben.
// Dadurch kann man sehr einfach viele verschiedene Parameter auslesen,
// ohne für jeden einzelnen den gleichen Code zu schreiben.

      // 4. (Optional) Ausführliches Logging der Anfrage
static void setIfArgInt(const String& name, int& ref) {
  // Prüfen: Hat die Anfrage überhaupt ein Argument mit dem gewünschten Namen?
  // Beispiel: Wenn die App "?powerOn=1" schickt, dann gibt hasArg("powerOn") true zurück.
  if (!Webserver.hasArg(name)) {
    // Wenn das Argument nicht existiert, nichts tun und einfach zurückkehren.
    return;
  }
  // Variable für den umgewandelten Wert vorbereiten
  int parsedValue = 0;

      // 5. Die aktuellen Parameter sichern (prev) und eine Kopie (next) anlegen,
      //    in die die neuen Werte übernommen werden.
  // Versuchen, den Wert aus der Anfrage flexibel in eine Zahl umzuwandeln.
  // parseFlexibleInt akzeptiert dabei auch "true", "on", "yes", "1" usw.

      // 6. Alle möglichen Parameter aus der Anfrage auslesen und in next übernehmen.
      //    Dafür werden die Hilfsfunktionen setIfArgInt, setIfArgDouble, setIfArgStr genutzt.
      //    So kann die App beliebige Kombinationen von Einstellungen schicken.

      // --- Verbindungs- und Power-Flags ---
  if (parseFlexibleInt(Webserver.arg(name), parsedValue)) {
    // Wenn die Umwandlung geklappt hat, schreibe den Wert in die Zielvariable (ref)
    ref = parsedValue;
  }

      // --- WLAN ---
  // Falls die Umwandlung nicht klappt (z.B. ungültiger Text), bleibt ref unverändert.
}

      // --- Visualisierung (Helligkeit, Farben) ---
// Diese Hilfsfunktion prüft, ob ein bestimmter Parameter (z.B. "brightness")
// in der HTTP-Anfrage der App enthalten ist. Falls ja, wird der Wert aus der Anfrage
// als Kommazahl (double) interpretiert und in die übergebene Variable (ref) geschrieben.
// Das ist z.B. wichtig für Werte wie die Helligkeit, die nicht nur ganzzahlig sind.
static void setIfArgDouble(const String& name, double& ref) {
  // Prüfen: Hat die Anfrage überhaupt ein Argument mit dem gewünschten Namen?
  if (Webserver.hasArg(name)) {
    // Wenn ja, wandle den Wert in eine Kommazahl (double) um und schreibe ihn in ref.
    // Beispiel: "?brightness=0.75" wird zu 0.75
    ref = Webserver.arg(name).toDouble();
  }
  // Falls das Argument nicht existiert, bleibt ref unverändert.

      // --- Automation (Nachtmodus, Displayzeiten) ---
}
// Diese Hilfsfunktion prüft, ob ein bestimmter Parameter (z.B. "ssid" oder "password")
// in der HTTP-Anfrage der App enthalten ist. Falls ja, wird der Wert als Text (String)
// aus der Anfrage ausgelesen und in den übergebenen Puffer (buf) kopiert.
// len gibt dabei die maximale Länge des Puffers an, damit nichts "überläuft".

      // --- Wecker ---
// Das ist wichtig für Zeichenketten wie WLAN-Namen oder Passwörter.
static void setIfArgStr(const String& name, char* buf, size_t len) {
  // Prüfen: Hat die Anfrage überhaupt ein Argument mit dem gewünschten Namen?

      // --- Timer ---
  if (Webserver.hasArg(name)) {
    // Wenn ja, kopiere den Text aus der Anfrage in den Zielpuffer (buf).
    // Es wird automatisch darauf geachtet, dass maximal len Zeichen geschrieben werden.
    // Beispiel: "?ssid=MeinWLAN" kopiert "MeinWLAN" in buf.
    Webserver.arg(name).toCharArray(buf, len);
  }
  // Falls das Argument nicht existiert, bleibt buf unverändert.

      // --- Offline-Zeit (Uhrzeit setzen im Offline-Modus) ---
}

// Diese Hilfsfunktion vergleicht zwei Text-Strings (C-Strings, also char-Arrays)
// und prüft, ob sie genau gleich sind.
// Sie ist besonders nützlich, um z.B. zu erkennen, ob sich ein WLAN-Name oder Passwort geändert hat.
//
// Rückgabewert: true, wenn beide Strings gleich sind (gleicher Text), sonst false.
//
// Spezialfall: Wenn einer der beiden Zeiger NULL ist (also auf nichts zeigt),
// dann sind sie nur dann "gleich", wenn BEIDE NULL sind.
static bool strneq(const char* a, const char* b) {

      // --- Notifications (Benachrichtigungen) ---
  // Prüfen: Zeigt einer der beiden Zeiger auf nichts (NULL)?
  if (!a || !b) return a == b;
  // Wenn beide gültig sind, vergleiche die Zeichenkette Zeichen für Zeichen.
  // strcmp gibt 0 zurück, wenn beide Strings exakt gleich sind.

      // 7. Strikte 0/1-Logik für Notifications: Nur explizite Änderungen übernehmen.
      //    Das verhindert, dass unbeteiligte POSTs versehentlich den Zustand ändern.
  return strcmp(a, b) == 0;
}

// Diese Funktion prüft, ob sich die WLAN-Zugangsdaten (SSID oder Passwort) geändert haben.
// Falls ja, wird die WLAN-Verbindung des ESP neu aufgebaut (Reconnect),
// damit die Uhr sich mit dem neuen Netzwerk verbinden kann.
//
// prevP: Die alten Parameter (vorherige SSID/Passwort)
// newP:  Die neuen Parameter (neue SSID/Passwort)
static void reconnectWifiIfNeeded(const Parameter_t& prevP, const Parameter_t& newP) {
  // 1. Prüfen, ob sich SSID oder Passwort geändert haben.
  //    strneq prüft, ob die Strings gleich sind. Wenn einer unterschiedlich ist, muss reconnect gemacht werden.
  bool credsChanged = !strneq(prevP.ssid, newP.ssid) || !strneq(prevP.password, newP.password);
  if (!credsChanged) return; // Wenn nichts geändert wurde, nichts tun.

  // 2. Sonderfall: Neue SSID ist leer → Kein Reconnect, sondern ignorieren (z.B. nach Werksreset)
  if (strlen(newP.ssid) == 0) {

      // 8. Konfliktbehandlung zwischen Timer, Alarm und Notification
      //    (z.B. wenn mehrere Enable-Flags gleichzeitig gesendet werden)
      //    Ziel: Nur die gewünschte Domäne ändern, die anderen stabil halten.
    Serial.println("[WIFI] Neue SSID leer – überspringe Reconnect.");
    return;
  }

  // 3. Ausgabe für Debugging: Es wird ein Reconnect gestartet
  Serial.println("[WIFI] WLAN-Zugangsdaten geändert – starte Reconnect...");
  Serial.print("[WIFI] Neue SSID: "); Serial.println(newP.ssid);

  // 4. WLAN-Modus auf Station (STA) setzen, damit der ESP sich mit einem Router verbinden kann
  WiFi.mode(WIFI_STA);
  // 5. Alte Verbindung trennen (inkl. gespeicherter Daten)
  WiFi.disconnect(true);
  delay(100); // Kurze Pause, damit alles sauber getrennt wird

      // Wenn mehrere Domänen-Argumente gesendet wurden und intentDomain nicht gesetzt ist,
      // dann wird die Konflikt-Logik aktiviert, um versehentliche Überschreibungen zu verhindern.

  // 6. Mit den neuen Zugangsdaten verbinden

          // Prüfen, welche Domäne sich wirklich geändert hat
  WiFi.begin(newP.ssid, newP.password);

  // 7. Warten, bis die Verbindung steht (maximal 10 Sekunden)
  unsigned long start = millis();

          // Nur eine Domäne geändert → intent setzen
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(250); // Alle 250ms prüfen
    Serial.print("."); // Fortschritt anzeigen
  }
  Serial.println();

  // 8. Prüfen, ob die Verbindung erfolgreich war
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[WIFI] Verbunden: "); Serial.println(WiFi.localIP());
    Parameter.isConnected = 1; // Status auf "verbunden" setzen
    Parameter.offlineMode = 0; // Offline-Modus deaktivieren
    utcx = 0; // Zeitzone zurücksetzen für korrekte Sommer-/Winterzeit-Berechnung
  } else {
    Serial.println("[WIFI] Verbindung fehlgeschlagen (Timeout)");
    Parameter.isConnected = 0; // Status auf "nicht verbunden" setzen
  }
}

static void HandlerApiSetParameters() {
    // --- RESET: Wenn resetConfig gesetzt ist, führe Werksreset aus ---
    if (Webserver.hasArg("resetConfig") && Webserver.arg("resetConfig") == "1") {

          // Nur bei eindeutiger Absicht die anderen Domänen auf prev zurücksetzen.
      Serial.println("[API] Werksreset ausgelöst!");
      resetConfigData();
      saveConfigData();
      Webserver.send(200, "text/plain", "RESET OK");
      delay(500);
      ESP.restart();
      return;
    }
  parameterPostCounter++;


  bool hasAlarmEnableArg = Webserver.hasArg("alarmEnable");
  bool hasTimerEnableArg = Webserver.hasArg("timerEnable");
  if (hasAlarmEnableArg) {
    alarmEnableArgPostCounter = parameterPostCounter;
  }

  if (hasTimerEnableArg) {
    timerEnableArgPostCounter = parameterPostCounter;
  }

  if (API_VERBOSE_LOGS) {
    Serial.println("======================================");
    Serial.println("[API] POST /api/parameters - Empfange Parameter vom Client");
    Serial.print("Client IP: ");
    Serial.println(Webserver.client().remoteIP());
    Serial.print("Anzahl Parameter: ");
    Serial.println(Webserver.args());
    Serial.println("--------------------------------------");
  }

  // Vorherige Parameter sichern (alt) und neue in Kopie aufbauen
  Parameter_t prev = Parameter;
  Parameter_t next = prev;

  // Verbindungs- und Power-Flags
  setIfArgInt("powerOn", next.powerOn);

      // 9. Prüfen, welche Werte sich wirklich geändert haben (für Statistik/Debugging)
  setIfArgInt("isConnected", next.isConnected);
  setIfArgInt("loginSaved", next.LoginSaved);
  setIfArgInt("LoginSaved", next.LoginSaved);

  // WLAN
  setIfArgStr("ssid", next.ssid, sizeof(next.ssid));
  setIfArgStr("password", next.password, sizeof(next.password));

  // Visualisierung
  setIfArgDouble("brightness", next.brightness);
  setIfArgInt("colorRed", next.colorRed);
  setIfArgInt("colorGreen", next.colorGreen);
  setIfArgInt("colorBlue", next.colorBlue);
  // Legacy-App: alte Feldnamen weiterhin akzeptieren
  setIfArgInt("RGBValueRed", next.colorRed);
  setIfArgInt("RGBValueGreen", next.colorGreen);
  setIfArgInt("RGBValueBlue", next.colorBlue);
  // Weitere Legacy-Varianten
  setIfArgInt("rgbred", next.colorRed);
  setIfArgInt("rgbgreen", next.colorGreen);
  setIfArgInt("rgbblue", next.colorBlue);

  // Automation
  setIfArgInt("EnableNightMode", next.EnableNightMode);
  setIfArgInt("displayOffStunden", next.displayOffStunden);
  setIfArgInt("displayOffMinuten", next.displayOffMinuten);
  setIfArgInt("displayOnStunden", next.displayOnStunden);
  setIfArgInt("displayOnMinuten", next.displayOnMinuten);

  // Wecker
  setIfArgInt("alarmEnable", next.alarmEnable);
  setIfArgInt("alarmTimeStunden", next.alarmTimeStunden);
  setIfArgInt("alarmTimeMinuten", next.alarmTimeMinuten);

  // Timer
  setIfArgInt("timerEnable", next.timerEnable);
  setIfArgInt("timerDurationStunden", next.timerDurationStunden);
  setIfArgInt("timerDurationMinuten", next.timerDurationMinuten);
  setIfArgInt("timerDurationSekunden", next.timerDurationSekunden);
  setIfArgInt("timerAusloesungStunden", next.timerAusloesungStunden);
  setIfArgInt("timerAusloesungMinuten", next.timerAusloesungMinuten);

      // 10. Die neuen Werte global übernehmen, damit sie ab jetzt für die Uhr gelten
  setIfArgInt("timerAusloesungSekunden", next.timerAusloesungSekunden);

      // 11. Offline-Uhrzeit nur übernehmen, wenn sie sich wirklich geändert hat
      //     (verhindert, dass periodische POSTs die Uhr ständig zurücksetzen)

  // Offline-Zeit
  bool hasLocalTime = Webserver.hasArg("aktstunde") || Webserver.hasArg("aktminute") || Webserver.hasArg("aktsekunde");
  bool hasUtcTime   = Webserver.hasArg("utcaktstunde") || Webserver.hasArg("utcaktminute") || Webserver.hasArg("utcaktsekunde");
  bool offlineTimeProvided = hasLocalTime || hasUtcTime;
  setIfArgInt("offlineMode", next.offlineMode);
  setIfArgInt("aktstunde", next.aktstunde);

  setIfArgInt("aktminute", next.aktminute);
  setIfArgInt("aktsekunde", next.aktsekunde);
  // Legacy Keys weiterhin akzeptieren (explizit UTC)

  setIfArgInt("utcaktstunde", next.aktstunde);
  setIfArgInt("utcaktminute", next.aktminute);
  setIfArgInt("utcaktsekunde", next.aktsekunde);

  // Notifications
  bool hasNotificationEnableArg = Webserver.hasArg("notificationEnable");
  bool hasNewNotificationArg = Webserver.hasArg("newNotification");
  setIfArgInt("notificationEnable", next.notificationEnable);
  setIfArgInt("newNotification", next.newNotification);

  // Strikte 0/1-Logik fuer Benachrichtigungen.
  // Wichtig: Unbeteiligte POSTs duerfen den Notification-Zustand nicht veraendern.
  if (next.notificationEnable != 1) {
    next.notificationEnable = 0;

  }
  if (next.newNotification != 1) {
    next.newNotification = 0;
  }

  // Nur wenn notificationEnable explizit deaktiviert wurde, wird newNotification mit geloescht.
  if (hasNotificationEnableArg && next.notificationEnable == 0) {
    next.newNotification = 0;
  }
  // Strikte Regel: Ohne explizites newNotification=1 darf nie geblinkt werden.
  // Daher wird hier nichts automatisch auf 1 gesetzt.
  if (hasNotificationEnableArg &&

      prev.notificationEnable == 0 &&
      next.notificationEnable == 1 &&
      (!hasNewNotificationArg || next.newNotification == 0)) {
    next.newNotification = 0;
  }

  // Entkopplung der Domaenen: Timer, Alarm und Notification sollen sich
  // bei Full-Payload-POSTs nicht gegenseitig ueberschreiben.
  // WICHTIG: Nur dann konflikt-handling aktiv, wenn MEHRERE Enable-Flags
  // explizit in der selben Anfrage gesendet wurden.
  // Bei separaten sendTimerParameters()/sendAlarmParameters() Aufrufen mit intentDomain-Flag
  // gibt es keinen Konflikt, da nur eine Domäne Parameter sendet.

      // 12. (Optional) Debug-Ausgabe aller Parameter (nur bei Bedarf aktivieren)
  
  bool hasTimerArg = Webserver.hasArg("timerEnable") || Webserver.hasArg("timerDurationStunden") ||
                     Webserver.hasArg("timerDurationMinuten") || Webserver.hasArg("timerDurationSekunden") ||
                     Webserver.hasArg("timerAusloesungStunden") || Webserver.hasArg("timerAusloesungMinuten") ||
                     Webserver.hasArg("timerAusloesungSekunden");
  bool hasAlarmArg = Webserver.hasArg("alarmEnable") || Webserver.hasArg("alarmTimeStunden") ||
                     Webserver.hasArg("alarmTimeMinuten");
  bool hasNotificationArg = Webserver.hasArg("notificationEnable") || Webserver.hasArg("newNotification");
  
  // WICHTIG: Wenn intentDomain explizit gesetzt ist, vertraue diesem und ignoriere alte Konflikt-Logik
  // Erlaubte Werte: "timer", "alarm", "notification"
  String intentDomain = "";
  if (Webserver.hasArg("intentDomain")) {
    intentDomain = Webserver.arg("intentDomain");
  }
  
  int sentDomains = (hasTimerArg ? 1 : 0) + (hasAlarmArg ? 1 : 0) + (hasNotificationArg ? 1 : 0);

  // Nur wenn mehrere Domaenen-Argumente explizit gesendet wurden, aktiviere Konflikt-Logik
  // AUSNAHME: Wenn intentDomain gesetzt ist, aktualisiere nur diese Domain
  if (sentDomains > 1 && intentDomain.length() == 0) {
    int intent = 0; // 1=timer, 2=alarm, 3=notification, 0=ambiguous

    bool timerControlChanged = (next.timerEnable != prev.timerEnable);
    bool alarmControlChanged = (next.alarmEnable != prev.alarmEnable);
    bool notificationControlChanged = (next.notificationEnable != prev.notificationEnable) ||
                                      (next.newNotification != prev.newNotification);

    int controlChangedDomains = (timerControlChanged ? 1 : 0) +
                                (alarmControlChanged ? 1 : 0) +
                                (notificationControlChanged ? 1 : 0);

    if (controlChangedDomains == 1) {
      if (timerControlChanged) intent = 1;

      // 13. WLAN-Änderungen haben Priorität: Sofort behandeln und Antwort senden
      if (alarmControlChanged) intent = 2;
      if (notificationControlChanged) intent = 3;
    } else if (controlChangedDomains > 1) {

      // Konfliktregel:
      // - Sobald Notification-Control geaendert wurde, Notification priorisieren.
      // - Reiner Timer+Alarm Konflikt bleibt mehrdeutig (intent=0), damit
      //   weder Timer noch Alarm versehentlich ueberschrieben werden.
      if (notificationControlChanged) {
        intent = 3;
      } else if (alarmControlChanged && !timerControlChanged) {
        intent = 2;
      } else if (timerControlChanged && !alarmControlChanged) {
        intent = 1;
      }
    }

    // Nur bei eindeutiger Absicht die anderen Domaenen auf prev zuruecksetzen.
    if (intent != 0) {
      if (intent != 1) {
        next.timerEnable = prev.timerEnable;
        next.timerDurationStunden = prev.timerDurationStunden;

        next.timerDurationMinuten = prev.timerDurationMinuten;
        next.timerDurationSekunden = prev.timerDurationSekunden;
        next.timerAusloesungStunden = prev.timerAusloesungStunden;
        next.timerAusloesungMinuten = prev.timerAusloesungMinuten;
        next.timerAusloesungSekunden = prev.timerAusloesungSekunden;
      }

      if (intent != 2) {
        next.alarmEnable = prev.alarmEnable;
        next.alarmTimeStunden = prev.alarmTimeStunden;
        next.alarmTimeMinuten = prev.alarmTimeMinuten;
      }

      if (intent != 3) {
        next.notificationEnable = prev.notificationEnable;
        next.newNotification = prev.newNotification;
      }
    } else {
      // Mehrdeutiger Fall: alle drei Domaenen komplett stabil halten.
      next.timerEnable = prev.timerEnable;
      next.timerDurationStunden = prev.timerDurationStunden;
      next.timerDurationMinuten = prev.timerDurationMinuten;
      next.timerDurationSekunden = prev.timerDurationSekunden;
      next.timerAusloesungStunden = prev.timerAusloesungStunden;
      next.timerAusloesungMinuten = prev.timerAusloesungMinuten;
      next.timerAusloesungSekunden = prev.timerAusloesungSekunden;
      next.alarmEnable = prev.alarmEnable;
      next.alarmTimeStunden = prev.alarmTimeStunden;
      next.alarmTimeMinuten = prev.alarmTimeMinuten;
      next.notificationEnable = prev.notificationEnable;
      next.newNotification = prev.newNotification;
    }

  }

  // Änderungen ermitteln
  bool ledChanged = (next.colorRed != prev.colorRed) ||
                    (next.colorGreen != prev.colorGreen) ||
                    (next.colorBlue != prev.colorBlue) ||
                    (fabs(next.brightness - prev.brightness) > 0.0001);
  if (ledChanged) {
    ledChangePostCounter = parameterPostCounter;
  }
  bool powerChanged = (next.powerOn != prev.powerOn);
  if (powerChanged) {
    powerChangePostCounter = parameterPostCounter;
  }
  bool nightModeChanged = (next.EnableNightMode != prev.EnableNightMode) ||
                          (next.displayOffStunden != prev.displayOffStunden) ||
                          (next.displayOffMinuten != prev.displayOffMinuten) ||
                          (next.displayOnStunden != prev.displayOnStunden) ||
                          (next.displayOnMinuten != prev.displayOnMinuten);
  if (nightModeChanged) {
    nightModeChangePostCounter = parameterPostCounter;
  }

      // 14. Keine WLAN-Änderungen: Normale Parameter ZUERST Antwort senden, DANN speichern und LEDs updaten
  bool timerChanged = (next.timerEnable != prev.timerEnable) ||
                      (next.timerDurationStunden != prev.timerDurationStunden) ||
                      (next.timerDurationMinuten != prev.timerDurationMinuten) ||
      // Antwort SOFORT senden, bevor zeitintensive Operationen (SaveParameter, LED-Update)
                      (next.timerDurationSekunden != prev.timerDurationSekunden) ||
                      (next.timerAusloesungStunden != prev.timerAusloesungStunden) ||
                      (next.timerAusloesungMinuten != prev.timerAusloesungMinuten) ||
                      (next.timerAusloesungSekunden != prev.timerAusloesungSekunden);
  if (timerChanged) {
    timerChangePostCounter = parameterPostCounter;
      // JETZT erst speichern (nach HTTP-Antwort!)
  }
  bool notificationChanged = (next.notificationEnable != prev.notificationEnable) ||
                            (next.newNotification != prev.newNotification);
  if (notificationChanged) {
    notificationChangePostCounter = parameterPostCounter;
  }
      // LEDs nach dem Speichern aktualisieren
  bool alarmChanged = (next.alarmEnable != prev.alarmEnable) ||
                      (next.alarmTimeStunden != prev.alarmTimeStunden) ||
                      (next.alarmTimeMinuten != prev.alarmTimeMinuten);
  if (alarmChanged) {
    alarmChangePostCounter = parameterPostCounter;
  }
      // (Optional) Zusammenfassung der wichtigsten Werte ausgeben
  bool wifiChanged = (!strneq(prev.ssid, next.ssid)) || (!strneq(prev.password, next.password));

  // Neue Werte global übernehmen, damit immer die empfangenen Parameter gelten
  Parameter = next;

  // Offline-Uhrzeit nur bei echter Zeit-Änderung als neue Basis übernehmen,
  // damit periodische POSTs die Uhr nicht ständig zurücksetzen.
  bool offlineTimeChanged = (next.aktstunde != prev.aktstunde) ||
                            (next.aktminute != prev.aktminute) ||
                            (next.aktsekunde != prev.aktsekunde);
  if (Parameter.offlineMode == 1 && offlineTimeProvided && offlineTimeChanged) {
    if (Parameter.aktstunde >= 24) Parameter.aktstunde %= 24;
    if (Parameter.aktminute >= 60) Parameter.aktminute %= 60;
    if (Parameter.aktsekunde >= 60) Parameter.aktsekunde %= 60;

    int baseH = Parameter.aktstunde;
    int baseM = Parameter.aktminute;
    int baseS = Parameter.aktsekunde;

    // Wenn NUR lokale Felder (aktstunde/minute/sekunde) gesendet wurden, interpretiere sie als lokale Zeit (MEZ/MESZ)
    // und rechne auf UTC-Basis zurück (UTC = Lokal - utcx)
    if (hasLocalTime && !hasUtcTime) {
      int tz = (int)utcx;
      // Sicherheitsfallback: wenn utcx nicht initialisiert, im Zweifel Winterzeit annehmen
      if (tz <= 0) tz = 1;
      baseH = baseH - tz;
      while (baseH < 0) baseH += 24;
      baseH %= 24;
      if (API_VERBOSE_LOGS) {
        Serial.print("[OFFLINE] Lokale Zeit empfangen – konvertiere zu UTC mit utcx=");
        Serial.println(tz);
      }
    }

    aktstunde = (unsigned int)baseH;
    aktminute = (unsigned int)baseM;
    aktsekunde = (unsigned int)baseS;
    lastmillisSecond = millis();

    // Gewuenschte Event-Ausgabe: aktuelle gesetzte Uhrzeit bei neu gesendeter Zeit.
    unsigned int localHour = aktstunde + utcx;
    if (localHour >= 24) localHour -= 24;
    Serial.print("[TIME] GESETZT lokal=");
    Serial.print(localHour); Serial.print(":");
    Serial.print(aktminute); Serial.print(":");
    Serial.println(aktsekunde);

    if (API_VERBOSE_LOGS) {
      Serial.println("[OFFLINE] Uhrzeit aus POST übernommen und als Startpunkt gesetzt");
      Serial.print("[OFFLINE] Basis UTC: ");
      Serial.print(aktstunde); Serial.print(":");
      Serial.print(aktminute); Serial.print(":");
      Serial.println(aktsekunde);
    }
  } else if (Parameter.offlineMode == 1 && offlineTimeProvided && !offlineTimeChanged) {
    if (API_VERBOSE_LOGS) {
      Serial.println("[OFFLINE] Zeit aus POST unveraendert - Basis bleibt bestehen");
    }
  }

  // Debug-Ausgabe aller Parameter (gekürzt für bessere Performance)
  if (false) { // Nur bei Bedarf aktivieren
    Serial.println("[API] Empfangene Parameter:");
    Serial.print("ConfigSaved="); Serial.println(Parameter.ConfigSaved);
    Serial.print("powerOn="); Serial.println(Parameter.powerOn);
    Serial.print("isConnected="); Serial.println(Parameter.isConnected);
    Serial.print("LoginSaved="); Serial.println(Parameter.LoginSaved);
    Serial.print("ssid="); Serial.println(Parameter.ssid);
    Serial.print("password="); Serial.println(Parameter.password);
    Serial.print("brightness="); Serial.println(Parameter.brightness, 2);
    Serial.print("colorRed="); Serial.println(Parameter.colorRed);
    Serial.print("colorGreen="); Serial.println(Parameter.colorGreen);
    Serial.print("colorBlue="); Serial.println(Parameter.colorBlue);
    Serial.print("EnableNightMode="); Serial.println(Parameter.EnableNightMode);
    Serial.print("displayOffStunden="); Serial.println(Parameter.displayOffStunden);
    Serial.print("displayOffMinuten="); Serial.println(Parameter.displayOffMinuten);
    Serial.print("displayOnStunden="); Serial.println(Parameter.displayOnStunden);
    Serial.print("displayOnMinuten="); Serial.println(Parameter.displayOnMinuten);
    Serial.print("alarmEnable="); Serial.println(Parameter.alarmEnable);
    Serial.print("alarmTimeStunden="); Serial.println(Parameter.alarmTimeStunden);
    Serial.print("alarmTimeMinuten="); Serial.println(Parameter.alarmTimeMinuten);
    Serial.print("timerEnable="); Serial.println(Parameter.timerEnable);
    Serial.print("timerDurationStunden="); Serial.println(Parameter.timerDurationStunden);
    Serial.print("timerDurationMinuten="); Serial.println(Parameter.timerDurationMinuten);
    Serial.print("timerDurationSekunden="); Serial.println(Parameter.timerDurationSekunden);
    Serial.print("timerAusloesungStunden="); Serial.println(Parameter.timerAusloesungStunden);
    Serial.print("timerAusloesungMinuten="); Serial.println(Parameter.timerAusloesungMinuten);
    Serial.print("timerAusloesungSekunden="); Serial.println(Parameter.timerAusloesungSekunden);
    Serial.print("offlineMode="); Serial.println(Parameter.offlineMode);
    Serial.print("aktsekunde="); Serial.println(Parameter.aktsekunde);
    Serial.print("aktminute="); Serial.println(Parameter.aktminute);
    Serial.print("aktstunde="); Serial.println(Parameter.aktstunde);
    Serial.print("notificationEnable="); Serial.println(Parameter.notificationEnable);
    Serial.print("newNotification="); Serial.println(Parameter.newNotification);
  }

  // WLAN-Änderungen haben Priorität - sofort behandeln und Antwort senden
  if (wifiChanged) {
    String newSsid = String(next.ssid);
    String newPwd  = String(next.password);

    // Sonderfall: "esp", "esp-access-point" oder leere SSID => sofort in AP-Modus wechseln via Neustart
    if (newSsid.length() == 0 || newSsid.equalsIgnoreCase("esp") || newSsid.equalsIgnoreCase("esp-access-point")) {
      Serial.println("[WIFI] Leere/esp SSID empfangen – speichere leer und starte in AP-Modus neu");
      Parameter.LoginSaved = 0;
      Parameter.isConnected = 0;
      Parameter.ssid[0] = '\0';
      Parameter.password[0] = '\0';
      Parameter.offlineMode = 1; // AP-Modus: Offline-Modus aktivieren
      // Antwort ZUERST senden, dann speichern
      sendCorsHeaders();
      Webserver.send(200, "application/json", "{\"ok\":true,\"action\":\"reboot_to_ap\"}");
      Webserver.client().flush();
      delay(50); // Kurze Pause für Client
      saveConfigData();
      delay(100);
      ESP.restart();
      return;
    }

    // Normale SSID: Antwort ZUERST senden, dann speichern und verbinden
    Serial.println("[WIFI] Neue WLAN-Zugangsdaten empfangen");
    Serial.print("[WIFI] SSID: "); Serial.println(newSsid);
    
    strncpy(Parameter.ssid, newSsid.c_str(), sizeof(Parameter.ssid) - 1);
    Parameter.ssid[sizeof(Parameter.ssid) - 1] = '\0';
    strncpy(Parameter.password, newPwd.c_str(), sizeof(Parameter.password) - 1);
    Parameter.password[sizeof(Parameter.password) - 1] = '\0';
    Parameter.LoginSaved = 1;
    
    // WICHTIG: Antwort SOFORT senden, BEVOR WiFi-Modus geändert wird!
    sendCorsHeaders();
    Webserver.send(200, "application/json", "{\"ok\":true,\"action\":\"connecting\"}");
    Webserver.client().flush();
    delay(100); // Pause, damit Client die Antwort sicher erhält
    
    // Jetzt speichern (nach HTTP-Antwort!)
    Serial.println("[WIFI] Speichere Zugangsdaten...");
    saveConfigData();
    
    // Jetzt WiFi verbinden (nach Antwort an Client)
    Serial.println("[WIFI] Wechsle zu STA und verbinde...");
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.disconnect(true);
    delay(100);
    WiFi.begin(newSsid.c_str(), newPwd.c_str());
    
    Serial.print("[WIFI] Verbinde");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(10);
      Serial.print(".");
      yield(); // Watchdog füttern + höhere Request-Priorität
    }
    Serial.println();
    
    if (WiFi.status() == WL_CONNECTED) {
      NoWifi = LOW; // Fix: WLAN-Status korrekt setzen
      Serial.print("[WIFI] Verbunden! IP: "); Serial.println(WiFi.localIP());
      Parameter.isConnected = 1;
      Parameter.offlineMode = 0; // WLAN verbunden: Offline-Modus deaktivieren
      utcx = 0; // Zeitzone zurücksetzen für korrekte Sommer-/Winterzeit-Berechnung
      saveConfigData();
      // NEU: Triggere sofortigen NTP-Sync im Hintergrund (loop)
      extern unsigned long newsecsSince1900;
      extern unsigned int oldmezstunde;
      newsecsSince1900 = 0;
      oldmezstunde = 99;
      Serial.println("======================================");
      Serial.println();
      return; // Antwort wurde bereits gesendet, return hier verhindert doppelte Antwort
    } else {
      Serial.println("[WIFI] Verbindung fehlgeschlagen – bleibe im AP-Modus");
      Parameter.isConnected = 0;
      Parameter.offlineMode = 1; // AP-Modus: Offline-Modus aktivieren
      saveConfigData();
      Serial.println("======================================");
      Serial.println();
      return; // Antwort wurde bereits gesendet, return hier verhindert doppelte Antwort
    }
  }

  // Keine WLAN-Änderungen: Normale Parameter ZUERST Antwort senden, DANN speichern und LEDs updaten
  if (API_VERBOSE_LOGS) {
    Serial.println("--------------------------------------");
  }
  
  // WICHTIG: Antwort SOFORT senden, bevor zeitintensive Operationen (SaveParameter, LED-Update)
  sendCorsHeaders();
  Webserver.send(200, "application/json", "{\"ok\":true}");
  Webserver.client().flush(); // Sicherstellen, dass alle Daten gesendet wurden
  if (API_VERBOSE_LOGS) {
    Serial.println("[API] Antwort an Client gesendet");
  }
  
  // JETZT erst speichern (nach HTTP-Antwort!)
  bool saved = saveConfigData();
  if (!saved) {
    Serial.println("[API] FEHLER: Parameter konnten nicht gespeichert werden");
  } else if (API_VERBOSE_LOGS) {
    Serial.println("[API] Parameter gespeichert");
  }
  
  // LEDs nach dem Speichern aktualisieren
  if (ledChanged) {
    updateDisplayAfterConfigChange();
    if (API_VERBOSE_LOGS) {
      Serial.println("LED-Farben aktualisiert");
    }
  }
  
  if (API_VERBOSE_LOGS) {
    Serial.print("powerOn=");
    Serial.print(Parameter.powerOn);
    Serial.print(", brightness=");
    Serial.print(Parameter.brightness);
    Serial.print(", RGB=(");
    Serial.print(Parameter.colorRed);
    Serial.print(",");
    Serial.print(Parameter.colorGreen);
    Serial.print(",");
    Serial.print(Parameter.colorBlue);
    Serial.println(")");

    Serial.print("alarmEnable=");
    Serial.print(Parameter.alarmEnable);
    Serial.print(", alarmTime=");
    Serial.print(Parameter.alarmTimeStunden);
    Serial.print(":");
    Serial.println(Parameter.alarmTimeMinuten);

    Serial.print("timerEnable=");
    Serial.print(Parameter.timerEnable);
    Serial.print(", timerDuration=");
    Serial.print(Parameter.timerDurationStunden);
    Serial.print(":");
    Serial.print(Parameter.timerDurationMinuten);
    Serial.print(":");
    Serial.print(Parameter.timerDurationSekunden);
    Serial.print(", timerAusloesung=");
    Serial.print(Parameter.timerAusloesungStunden);
    Serial.print(":");
    Serial.print(Parameter.timerAusloesungMinuten);
    Serial.print(":");
    Serial.println(Parameter.timerAusloesungSekunden);

    Serial.println("======================================");
    Serial.println();
  }
}

// Diese Funktion beantwortet sogenannte "OPTIONS"-Anfragen, die von modernen Browsern
// automatisch vor manchen API-Aufrufen gesendet werden (CORS preflight).
// Das ist ein Sicherheitsmechanismus: Der Browser fragt damit beim Server nach,
// ob bestimmte Anfragen (z.B. POST mit speziellen Headern) überhaupt erlaubt sind.
//
// Die Funktion sorgt dafür, dass die richtigen CORS-Header gesendet werden,
// damit die App im Browser problemlos mit dem ESP kommunizieren kann.
// Ohne diese Antwort würden viele Browser-Anfragen blockiert werden!
static void HandlerApiOptions() {
  // (Optional) Ausführliches Logging: Zeigt an, dass eine OPTIONS-Anfrage angekommen ist
  if (API_VERBOSE_LOGS) {
    Serial.println("[API] OPTIONS request empfangen (CORS preflight)");
    Serial.print("Client IP: ");
    Serial.println(Webserver.client().remoteIP());
  }
  // 1. Die nötigen CORS-Header anhängen (siehe sendCorsHeaders)
  sendCorsHeaders();
  // 2. Antwort mit Statuscode 204 (No Content) senden
  //    Das bedeutet: Anfrage erfolgreich, aber es gibt keinen Inhalt zurück
  Webserver.send(204);
  // 3. Sicherstellen, dass wirklich alle Daten an den Client übertragen wurden
  Webserver.client().flush();
  // 4. Kurze Pause, damit der Client die Antwort sicher verarbeiten kann
  delay(1);
}

// Diese Funktion wird aufgerufen, wenn eine unbekannte oder ungültige HTTP-Anfrage
// beim ESP-Webserver ankommt (z.B. eine nicht unterstützte URL oder Methode).
// Sie gibt alle wichtigen Infos zur Anfrage auf die serielle Konsole aus,
// damit man beim Debuggen sofort sieht, was der Client geschickt hat.
//
// Das hilft, Fehlerquellen zu finden (z.B. Tippfehler in der URL, falsche Methode, unerwartete Parameter).
void logInvalidRequest() {
  // 1. Auffällige Markierung, damit der Fehler im Log sofort ins Auge fällt
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
  Serial.println("[HTTP] UNBEKANNTER REQUEST EMPFANGEN!");

  // 2. IP-Adresse des Clients ausgeben (wer hat die Anfrage geschickt?)
  Serial.print("Client IP: ");
  Serial.println(Webserver.client().remoteIP());

  // 3. HTTP-Methode anzeigen (GET, POST, PUT, DELETE, OPTIONS, ...)
  Serial.print("Method: ");
  switch(Webserver.method()) {
    case HTTP_GET: Serial.println("GET"); break;
    case HTTP_POST: Serial.println("POST"); break;
    case HTTP_PUT: Serial.println("PUT"); break;
    case HTTP_DELETE: Serial.println("DELETE"); break;
    case HTTP_OPTIONS: Serial.println("OPTIONS"); break;
    default: Serial.println("UNKNOWN"); break;
  }

  // 4. Angeforderte Adresse (URI) ausgeben
  Serial.print("URI: ");
  Serial.println(Webserver.uri());

  // 5. Anzahl und Inhalt aller mitgesendeten Argumente (Parameter) anzeigen
  Serial.print("Anzahl Args: ");
  Serial.println(Webserver.args());
  for(int i = 0; i < Webserver.args(); i++) {
    Serial.print("  ");
    Serial.print(Webserver.argName(i));
    Serial.print(" = ");
    Serial.println(Webserver.arg(i));
  }

  // 6. Abschlussmarkierung für bessere Übersicht im Log
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
  Serial.println();
}

// Diese Funktion registriert alle HTTP-Routen (also die "Adressen"),
// unter denen die App oder andere Clients mit dem ESP-Webserver kommunizieren können.
// Hier wird festgelegt, welche Funktion auf welche Anfrage reagiert.
//
// Das ist wie ein "Stundenplan" für den Webserver: Bei welcher URL und Methode
// soll welche Funktion ausgeführt werden?
//
// So weiß der Server z.B.: Wenn jemand /api/ping per GET aufruft, dann HandlerApiPing ausführen.
void registerApiRoutes() {
  // 1. /api/ping (GET): Prüft, ob der ESP erreichbar ist (Antwort: "pong")
  Webserver.on("/api/ping", HTTP_GET, HandlerApiPing);

  // 2. /api/parameters (GET): Liefert alle aktuellen Einstellungen und Statuswerte als JSON
  Webserver.on("/api/parameters", HTTP_GET, HandlerApiGetParameters);

  // 3. /api/parameters (POST): Nimmt neue Einstellungen entgegen und übernimmt sie
  Webserver.on("/api/parameters", HTTP_POST, HandlerApiSetParameters);

  // 4. /api/parameters (OPTIONS): Beantwortet CORS-Preflight-Anfragen für Browser-Kompatibilität
  Webserver.on("/api/parameters", HTTP_OPTIONS, HandlerApiOptions);
}