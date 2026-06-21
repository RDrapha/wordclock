/// Diese Datei ist der zentrale Einstiegspunkt für einen plattformübergreifenden "Restart" in Flutter.
///
/// Sie sorgt dafür, dass immer die richtige Implementierung für die aktuelle Plattform verwendet wird:
/// - Im Web: Seite wird neu geladen (siehe restart_helper_web.dart)
/// - Auf Mobile/Desktop: App wird beendet (siehe restart_helper_io.dart)
/// - Auf nicht unterstützten Plattformen: Fehler (siehe restart_helper_stub.dart)
///
/// Das funktioniert durch "conditional imports": Je nach Plattform wird automatisch die passende Datei eingebunden.
/// So kann überall im Code einfach restartApp() aufgerufen werden, ohne sich um die Plattform zu kümmern.

import 'restart_helper_stub.dart'
    if (dart.library.html) 'restart_helper_web.dart'
    if (dart.library.io) 'restart_helper_io.dart';

/// Startet die App neu (plattformabhängig).
///
/// Ruft intern restartAppPlatform() auf, das je nach Plattform unterschiedlich implementiert ist.
void restartApp() {
  restartAppPlatform();
}
