// Diese Datei enthält die Web-spezifische Variante der Restart-Hilfsfunktion.
// Sie wird verwendet, wenn die App im Browser läuft (Flutter Web).
//
// Wofür braucht man das?
// → Damit der Code überall restartAppPlatform() aufrufen kann,
//    aber im Web ein "Neustart" einfach ein Neuladen der Seite ist.
//
// Die IO-Variante (restart_helper_io.dart) schließt die App auf echten Geräten.
// Die Stub-Variante (restart_helper_stub.dart) wirft einen Fehler auf nicht unterstützten Plattformen.
// Diese Web-Variante lädt einfach die aktuelle Seite neu.

// ignore: avoid_web_libraries_in_flutter
import 'dart:html' as html;

void restartAppPlatform() {
  // Im Web: Seite neu laden, um einen "App-Neustart" zu simulieren.
  html.window.location.reload();
}
