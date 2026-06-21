#ifndef STATE_H
#define STATE_H

typedef struct {

  int ConfigSaved = 0;

  int powerOn = 1; //Parameter zum Ein/Ausschalten der UhrUhr ein/aus
  int isConnected =
      0; //0 = nicht verbunden, 1 = verbunden 

  // Verbindungs-Parameter
  int LoginSaved =
      0; //0 = erstes Mal verbinden/einstellen, 1 = verbunden 
  char ssid[40] = ""; //SSID des aktuell verbundenen WLANs (char-Array für EEPROM)
  char password[40] = ""; //Passwort des aktuell verbundenen WLANs (char-Array für EEPROM)

  // Visualisierungs-Parameter
  double brightness =
      70; //Helligkeit (-> wird direkt in RGB-Werte umgesetzt -> im ESP-Code um Farbe zurückrechnen zu können)
  int colorRed =
      36; //Rotanteil der ausgewählten Farbe 
  int colorGreen =
      36; //Grünanteil der ausgewählten Farbe 
  int colorBlue =
      36; //Blauanteil der ausgewählten Farbe 
 
  // Automatisierungs-Parameter
  int EnableNightMode =
      0; //Automatisches Ein/Ausschalten aktivieren/deaktivieren 
  int displayOffStunden =
      0; //Stundenzahl der Zeit zum Ausschalten der Uhr 
  int displayOffMinuten = 0; //Minutenzahl der Zeit zum Ausschalten der Uhr
  int displayOnStunden =
      0; //Stundenzahl der Zeit zum Einschalten der Uhr 
  int displayOnMinuten = 0; //Minutenzahl der Zeit zum Einschalten der Uhr

  // Wecker-Parameter
  int alarmEnable = 0; //Wecker aktiveren/deaktivieren 
  int alarmTimeStunden =
      0; //Stundenzahl der Uhrzeit zum Auslösen des Weckers 
  int alarmTimeMinuten = 0; //Minutenzahl der Uhrzeit zum Auslösen des Weckers

  // Timer-Parameter
  int timerEnable = 0; //Timer aktivieren/deaktivieren
  int timerDurationStunden = 0;
  int timerDurationMinuten = 0;
  int timerDurationSekunden = 0;
  int timerAusloesungStunden = 0;
  int timerAusloesungMinuten = 0;
  int timerAusloesungSekunden = 0;


  // Offline-Modus Parameter
  int offlineMode =
      0; //Offline Modus aktivieren/deaktiveren
  int aktsekunde =
      0; //aktuelle Sekunde UTC 
  int aktminute =
      0; //aktuelle Minute UTC 
  int aktstunde =
      0; //aktuelle Stunde UTC 

  // Benachrichtigungs-Parameter
  int notificationEnable =
      0; //Benachrichtigungsanzeige aktivieren/deaktiveren 
  int newNotification = 0; //Neue Benachrichtigung
  
} Parameter_t;



#endif
