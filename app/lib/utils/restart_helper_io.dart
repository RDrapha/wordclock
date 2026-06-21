// Diese Datei enthält eine Hilfsfunktion, um die App auf mobilen Geräten (Android/iOS)
// oder Desktop (Windows/macOS) neu zu starten bzw. zu beenden.
// Sie wird NICHT im Web verwendet, sondern nur auf "echten" Geräten.
//
// Wofür braucht man das?
// → Wenn z.B. nach einer bestimmten Einstellung oder Aktion die App komplett neu gestartet
//    oder beendet werden soll (z.B. nach einem WLAN-Wechsel oder Werksreset).
//
// Die Funktion restartAppPlatform() sorgt dafür, dass die App geschlossen wird.
// Das ist auf mobilen Plattformen der empfohlene Weg, um einen "Neustart" zu simulieren.

import 'package:flutter/services.dart';

void restartAppPlatform() {
  // Schließt die App (wie ein Neustart) auf Android/iOS/Windows/macOS.
  // Im Web funktioniert das nicht, dort wird diese Datei nicht verwendet.
  SystemNavigator.pop();
}
