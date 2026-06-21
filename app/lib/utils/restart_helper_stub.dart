// Diese Datei ist ein sogenannter "Stub" (Platzhalter) für Plattformen,
// auf denen ein Neustart der App nicht unterstützt wird – zum Beispiel im Web.
//
// Wofür braucht man das?
// → Damit der Code überall die Funktion restartAppPlatform() aufrufen kann,
//    aber auf Plattformen wie Web einfach eine Fehlermeldung kommt.
//
// Die IO-Variante (restart_helper_io.dart) macht auf echten Geräten einen Neustart.
// Diese Stub-Variante wirft immer einen Fehler, falls sie doch aufgerufen wird.
//
// So bleibt der Code überall gleich, aber das Verhalten ist plattformspezifisch.

void restartAppPlatform() {
  // Wird auf nicht unterstützten Plattformen (z.B. Web) aufgerufen und wirft einen Fehler.
  throw UnsupportedError('Platform not supported');
}
