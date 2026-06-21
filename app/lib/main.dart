import 'dart:async';
import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'cards/card_visualisation.dart' as visual;
import 'cards/card_connections.dart' as conn;
import 'cards/card_notification.dart' as notif;
import 'cards/card_timer.dart' as timer;
import 'cards/card_alarm.dart' as alarm;
import 'cards/card_automation.dart' as automation;
import 'cards/card_offline_mode.dart' as offline;
import 'services/esp_api.dart' as esp;
import 'utils/restart_helper.dart';
import 'utils/quit_helper.dart';

// UI-only test mode: disable all ESP communication and related connection
// dialogs/popups. Set to true for UI-only testing.
const bool kUiOnlyMode = false;

void main() {
  runApp(const MainApp());
}

/// Haupt-App-Widget
class MainApp extends StatelessWidget {
  const MainApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      debugShowCheckedModeBanner: false,
      title: 'WordClock',
      theme: ThemeData(
        primarySwatch: Colors.blueGrey,
        fontFamily: 'Roboto',
        useMaterial3: true,
      ),
      home: SplashScreen(
        next: const HomeScaffold(),
        duration: const Duration(seconds: 10),
      ),
    );
  }
}

// Startup / cross-widget connection state used while the splash runs.
int initialIsConnected =
    kUiOnlyMode ? 1 : -1; // -1 = unknown, 0 = not connected, 1 = connected
bool _startupConnectionError = false;

// Completer der signalisiert, dass die UI die ESP-Daten erfolgreich geladen
// und gerendert hat. Der SplashScreen wartet darauf, bevor er verschwindet.
final Completer<void> _uiReadyWithEspData = Completer<void>();

// Startup discovery with extended timeout to ensure connection state is known
// before showing the main UI. Uses waitForBase() which retries with backoff.
Future<void> getParametersFromESP() async {
  if (kUiOnlyMode) {
    initialIsConnected = 1;
    _startupConnectionError = false;
    debugPrint('[Startup] UI_ONLY_MODE active: skipping ESP discovery/fetch');
    return;
  }
  try {
    debugPrint('[Startup] Searching for ESP with extended timeout...');
    final base = await esp.EspApi.waitForBase(
      overallTimeout: const Duration(seconds: 10),
    );
    if (base == null) {
      initialIsConnected = 0;
      _startupConnectionError = false;
      debugPrint('[Startup] ESP not found after extended search');
      return;
    }
    // Discovery succeeded -> consider connected immediately.
    initialIsConnected = 1;
    _startupConnectionError = false;
    debugPrint('[Startup] Connected via \\${base.toString()}');
    // Try to fetch parameters to hydrate state, but do not downgrade
    // the connection flag if hydration fails. This avoids showing
    // "Nicht verbunden" when only the parameter fetch fails.
    try {
      await esp.EspApi.fetchParameters(base);
      debugPrint('[Startup] Parameters fetched successfully');
    } catch (e) {
      debugPrint('[Startup] Parameter fetch failed: \\${e.toString()}');
    }
  } catch (e) {
    debugPrint('[Startup] ESP discovery failed: \\${e.toString()}');
  }
}

/// Simple startup splash screen: black background with centered image.
class SplashScreen extends StatefulWidget {
  final Widget next;
  final Duration duration;

  // Optional initialization future. If provided the splash waits for this
  // future to complete. If null the splash waits for [duration].
  final Future<void>? initFuture;

  const SplashScreen({
    super.key,
    required this.next,
    this.duration = const Duration(seconds: 4),
    this.initFuture,
  });
  @override
  State<SplashScreen> createState() => _SplashScreenState();
}

class _SplashScreenState extends State<SplashScreen> {
  bool _done = false;

  @override
  void initState() {
    super.initState();
    WidgetsBinding.instance.addPostFrameCallback((_) async {
      // Precache the splash icon so it's available immediately, and
      // precache the large preview image. We will not transition away
      // from the splash until both the init/duration and the preview
      // image are ready. Use a timeout for the preview to avoid hanging
      // indefinitely if the asset is missing.
      final iconProvider = const AssetImage('assets/images/AppIcon2.png');
      final previewProvider = const AssetImage(
        'assets/images/wordclock_preview_new_2.png',
      );

      try {
        await precacheImage(iconProvider, context);
      } catch (_) {}

      Future<void> precachePreview() async {
        try {
          await precacheImage(previewProvider, context);
        } catch (_) {}
      }

      Future<void> waitForInit =
          widget.initFuture ?? Future.delayed(widget.duration);

      // Apply timeout to initFuture to ensure we don't hang indefinitely
      // if ESP connection or UI rendering fails.
      if (widget.initFuture != null) {
        waitForInit = waitForInit.timeout(
          widget.duration,
          onTimeout: () {
            debugPrint(
              '[SplashScreen] Timeout after ${widget.duration.inSeconds}s',
            );
          },
        );
      }

      // The initFuture (if provided) already calls getParametersFromESP(),
      // so we do NOT call it again here to avoid redundant discovery.
      // Just wait for the init future and precache the preview image.

      // Wait for both the init/duration and the preview (with a timeout).
      await Future.wait<void>([
        waitForInit,
        precachePreview().timeout(
          const Duration(seconds: 10),
          onTimeout: () {},
        ),
      ]);

      if (!mounted) return;
      setState(() => _done = true);
    });
  }

  @override
  Widget build(BuildContext context) {
    if (_done) return widget.next;

    return Scaffold(
      backgroundColor: const Color.fromARGB(255, 12, 12, 12),
      body: Center(
        child: Builder(
          builder: (ctx) {
            final dpr = MediaQuery.of(ctx).devicePixelRatio;
            final int cache = (256 * dpr).round();
            return Image.asset(
              'assets/images/AppIcon2.png',
              width: 256,
              height: 256,
              cacheWidth: cache,
              cacheHeight: cache,
              fit: BoxFit.contain,
            );
          },
        ),
      ),
    );
  }
}

class HomeScaffold extends StatefulWidget {
  const HomeScaffold({super.key});

  @override
  State<HomeScaffold> createState() => _HomeScaffoldState();
}

class _HomeScaffoldState extends State<HomeScaffold>
    with WidgetsBindingObserver {
  // Während wir Daten vom ESP hydratisieren, sollen Listener keine erneute
  // Rückrechnung der Werte auslösen (sonst würden die frisch geladenen
  // Farbwerte doppelt skaliert und verfälscht).
  bool _hydratingFromEsp = false;
  // MethodChannel für NotificationListenerService
  static const MethodChannel _notifChannel = MethodChannel(
    'notification_permission_channel',
  );
  // Track whether the preview image has been painted at least once. While
  // false we keep the scaffold background dark to avoid a brief white flash
  // when transitioning from the splash screen.
  bool _previewPainted = false;
  // When the user is automatically logged out due to inactivity we want the
  // UI to look like the clock is powered off without actually mutating the
  // canonical `powerOn` parameter. This overlay flag controls that visual
  // state and is cleared as soon as the user interacts again or reconnects.
  bool _inactivityUiOverlay = false;
  // True while startup/retry discovery is running; used to prevent temporary
  // dim overlays on cards during connection attempts.
  bool _espDiscoveryInProgress = true;
  // Prevent concurrent sends and track the in-flight dialog state.
  bool _sendingToEsp = false;

  bool get _communicationDisabled => kUiOnlyMode;
  // Globale Parameter
  int powerOn = 1; //Parameter zum Ein/Ausschalten der UhrUhr ein/aus
  bool newChanges =
      false; //Änderungen vorhanden (interner Paramter -> nicht im ESP-Code)
  int isConnected =
      0; //0 = nicht verbunden, 1 = verbunden (bereits in ESP-Code implementiert)

  // Verbindungs-Parameter
  int loginsaved =
      0; //0 = erstes Mal verbinden/einstellen, 1 = verbunden (bereits in ESP-Code implementiert)
  String ssid =
      ""; //SSID des aktuell verbundenen WLANs (bereits in ESP-Code implementiert)
  String password =
      ""; //Passwort des aktuell verbundenen WLANs (bereits in ESP-Code implementiert)

  // Controllers for the connections card so main can read entered values
  late final TextEditingController _ssidController;
  late final TextEditingController _passwordController;

  // Visualisierungs-Parameter
  double brightness =
      70; //Helligkeit (-> wird direkt in RGB-Werte umgesetzt -> im ESP-Code um Farbe zurückrechnen zu können)
  int selectedColorRed =
      36; //Rotanteil der ausgewählten Farbe (bereits in ESP-Code implementiert)
  int selectedColorGreen =
      36; //Grünanteil der ausgewählten Farbe (bereits in ESP-Code implementiert)
  int selectedColorBlue =
      36; //Blauanteil der ausgewählten Farbe (bereits in ESP-Code implementiert)
  ValueNotifier<Color>? colorNotifier; //Notifier für Farbänderungen
  ValueNotifier<double>?
  brightnessNotifier; //Notifier für Helligkeitsänderungen

  // Automatisierungs-Parameter
  int enableNightMode =
      0; //Automatisches Ein/Ausschalten aktivieren/deaktivieren (bereits in ESP-Code implementiert)
  int displayOffStunden =
      0; //Stundenzahl der Zeit zum Ausschalten der Uhr (=TimeDisplayOff, bereits in ESP-Code implementiert)
  int displayOffMinuten = 0; //Minutenzahl der Zeit zum Ausschalten der Uhr
  int displayOnStunden =
      0; //Stundenzahl der Zeit zum Einschalten der Uhr (=TimeDisplayOn, bereits in ESP-Code implementiert)
  int displayOnMinuten = 0; //Minutenzahl der Zeit zum Einschalten der Uhr

  // Wecker-Parameter
  int alarmEnable = 0; //Wecker aktiveren/deaktivieren (in ESP-Code: if-Abfrage)
  int alarmTimeStunden =
      0; //Stundenzahl der Uhrzeit zum Auslösen des Weckers (in ESP-Code: if-Abfrage mit mezaktstunde und mezaktminute)
  int alarmTimeMinuten = 0; //Minutenzahl der Uhrzeit zum Auslösen des Weckers

  // Timer-Parameter
  int timerEnable = 0; //Timer aktivieren/deaktivieren
  int timerDurationStunden = 0;
  int timerDurationMinuten = 0;
  int timerDurationSekunden = 0;
  int timerAusloesungStunden = 0;
  int timerAusloesungMinuten = 0;
  int timerAusloesungSekunden = 0;
  // Internal flag: expect the initial duration update right after a Start
  bool _expectingInitialTimerDuration = false;

  // Offline-Modus Parameter
  int offlineMode =
      0; //Offline Modus aktivieren/deaktiveren (in ESP-Code: if-Abfrage)
  int aktsekunde = 0; //aktuelle Sekunde (vormals utcaktsekunde)
  int aktminute = 0; //aktuelle Minute (vormals utcaktminute)
  int aktstunde =
      0; //aktuelle Stunde (vormals utcaktstunde, ab jetzt: lokale Zeit vom ESP)
  // Automatisch fortlaufende Zeit (startet von den akt*-Werten)
  int autoAktsekunde = 0;
  int autoAktminute = 0;
  int autoAktstunde = 0;
  Timer? _autoAktTicker;
  DateTime? _autoAktAnchor;
  int _autoAktStartSeconds = 0;
  final ValueNotifier<int> _autoAktHourNotifier = ValueNotifier<int>(0);
  final ValueNotifier<int> _autoAktMinuteNotifier = ValueNotifier<int>(0);
  final ValueNotifier<int> _autoAktMinuteMod5Notifier = ValueNotifier<int>(0);

  // Benachrichtigungs-Parameter
  int notificationEnable =
      0; //Benachrichtigungsanzeige aktivieren/deaktiveren (in ESP-Code: if(NotificationEnable&&NewNotification) dann LED an)
  int newNotification = 0; //Neue Benachrichtigung

  // Alarm/Timer Trigger States (für Preview-Anzeige)
  bool alarmFinished = false; //Wecker wurde ausgelöst
  bool timerFinished = false; //Timer wurde ausgelöst

  // --- Baseline (confirmed) values ---
  // When the user presses "Übernehmen" we snapshot the current settings
  // here and use these values as the comparison baseline for `newChanges`.
  late String _baseSsid;
  late String _basePassword;
  late double _baseBrightness;
  late int _baseSelectedColorRed;
  late int _baseSelectedColorGreen;
  late int _baseSelectedColorBlue;
  late int _baseEnableNightMode;
  late int _baseDisplayOffStunden;
  late int _baseDisplayOffMinuten;
  late int _baseDisplayOnStunden;
  late int _baseDisplayOnMinuten;
  late int _baseAlarmEnable;
  late int _baseAlarmTimeStunden;
  late int _baseAlarmTimeMinuten;
  late int _baseTimerEnable;
  late int _baseTimerAusloesungStunden;
  late int _baseTimerAusloesungMinuten;
  late int _baseTimerAusloesungSekunden;
  late int _baseTimerDurationStunden;
  late int _baseTimerDurationMinuten;
  late int _baseTimerDurationSekunden;
  late int _baseOfflineMode;
  late int _baseAktsekunde;
  late int _baseAktminute;
  late int _baseAktstunde;
  late int _baseNotificationEnable;

  // Handler für NotificationListenerService-Status
  Future<void> _handleNotificationStatusChanged(MethodCall call) async {
    if (call.method != 'onNotificationStatusChanged') return;
    final bool hasNotification = call.arguments == true;

    // Nur dann direkt an den ESP senden, wenn Notifications bereits
    // bestätigt aktiv sind (d.h. per Übernehmen an den ESP gesendet).
    final bool notificationsArmed =
        notificationEnable == 1 && _baseNotificationEnable == 1;

    if (notificationsArmed) {
      if (hasNotification && newNotification != 1) {
        setState(() => newNotification = 1);
        sendParametersToESP(showFeedback: false);
      } else if (!hasNotification && newNotification != 0) {
        setState(() => newNotification = 0);
        sendParametersToESP(showFeedback: false);
      }
      return;
    }

    // Falls Notifications nicht (bestätigt) aktiv sind: nur lokal zurücksetzen,
    // nichts senden.
    if (newNotification != 0) {
      setState(() => newNotification = 0);
    }
  }

  @override
  void initState() {
    super.initState();
    // Android NotificationListenerService-Status abonnieren
    _notifChannel.setMethodCallHandler(_handleNotificationStatusChanged);

    // Observe app lifecycle so we can cancel the timer if the app/web page
    // is backgrounded or closed.
    WidgetsBinding.instance.addObserver(this);
    _printVisualVars('init');
    // Initialize notifiers from the canonical state so the visual card can
    // update them directly without causing a full scaffold rebuild on every
    // user interaction (slider drag / swatch tap). The listeners update the
    // canonical ints stored here but intentionally do not call setState.

    // Initialize the visual card with the raw RGB values (no brightness
    // pre-scaling). The ESP expects the unscaled color channels; brightness
    // is sent separately via the dedicated field.
    final int initR = selectedColorRed.clamp(0, 255).toInt();
    final int initG = selectedColorGreen.clamp(0, 255).toInt();
    final int initB = selectedColorBlue.clamp(0, 255).toInt();
    colorNotifier = ValueNotifier<Color>(
      Color.fromARGB(255, initR, initG, initB),
    );
    colorNotifier!.addListener(_colorNotifierListener);
    // initialize brightness notifier and register listener so the visual
    // card can update the canonical brightness value without full rebuilds
    brightnessNotifier = ValueNotifier<double>(brightness);
    brightnessNotifier!.addListener(_brightnessNotifierListener);
    // Precache preview image to avoid decoding jank during first display on mobile.
    WidgetsBinding.instance.addPostFrameCallback((_) {
      precacheImage(
        const AssetImage('assets/images/wordclock_preview_new_2.png'),
        context,
      );
    });

    // Initialize text controllers for the connections card (seed with current values)
    _ssidController = TextEditingController(text: ssid);
    _passwordController = TextEditingController(text: password);

    // Initialize baseline snapshot from the current values so the first
    // comparison uses these initial settings as the "confirmed" ones.
    _baseSsid = ssid;
    _basePassword = password;
    _baseBrightness = brightness;
    _baseSelectedColorRed = selectedColorRed;
    _baseSelectedColorGreen = selectedColorGreen;
    _baseSelectedColorBlue = selectedColorBlue;
    _baseEnableNightMode = enableNightMode;
    _baseDisplayOffStunden = displayOffStunden;
    _baseDisplayOffMinuten = displayOffMinuten;
    _baseDisplayOnStunden = displayOnStunden;
    _baseDisplayOnMinuten = displayOnMinuten;
    _baseAlarmEnable = alarmEnable;
    _baseAlarmTimeStunden = alarmTimeStunden;
    _baseAlarmTimeMinuten = alarmTimeMinuten;
    _baseTimerEnable = timerEnable;
    _baseTimerAusloesungStunden = timerAusloesungStunden;
    _baseTimerAusloesungMinuten = timerAusloesungMinuten;
    _baseTimerAusloesungSekunden = timerAusloesungSekunden;
    _baseTimerDurationStunden = timerDurationStunden;
    _baseTimerDurationMinuten = timerDurationMinuten;
    _baseTimerDurationSekunden = timerDurationSekunden;
    _baseOfflineMode = offlineMode;
    _baseAktsekunde = aktsekunde;
    _baseAktminute = aktminute;
    _baseAktstunde = aktstunde;
    _baseNotificationEnable = notificationEnable;
    _restartAutoAktClockFromBase();

    // Apply any startup connection state collected during the splash.
    if (initialIsConnected >= 0) {
      isConnected = initialIsConnected;
      debugPrint('Applying initialIsConnected=$isConnected');
      if (_startupConnectionError) {
        // Per spec: if startup indicates i==1 (busy device) the app should
        // show the UI as if `powerOn == 0` and display a blocking dialog.
        powerOn = 0;
        // Show blocking dialog after first frame of the scaffold build.
        WidgetsBinding.instance.addPostFrameCallback((_) {
          _showBlockingDialog(
            title: 'Verbindungsfehler',
            message: 'Ein anderes Gerät hat aktuell Zugriff auf die WordClock.',
            buttonText: 'Erneut versuchen',
            buttonTextColor: Colors.white, // <-- korrekt
            buttonBackgroundColor: Colors.blueGrey,
            onButton: () async {
              try {
                await getParametersFromESP();
              } catch (_) {}
              // re-apply
              setState(() {
                isConnected =
                    initialIsConnected >= 0 ? initialIsConnected : isConnected;
                if (!_startupConnectionError) powerOn = 1;
              });
              if (!_startupConnectionError)
                Navigator.of(context, rootNavigator: true).pop();
            },
          );
        });
      }
    }

    // Start inactivity timer management
    // DEAKTIVIERT: Automatischer Logout nach Inaktivität
    // _resetInactivityTimer();

    // Startup: Show "Suche ESP" dialog, then "Lade Daten" dialog
    WidgetsBinding.instance.addPostFrameCallback((_) {
      if (!mounted) return;

      if (_communicationDisabled) {
        initialIsConnected = 1;
        setState(() {
          isConnected = 1;
          _espDiscoveryInProgress = false;
        });
        debugPrint(
          '[Startup] UI_ONLY_MODE active: skipping discovery dialogs and ESP sync',
        );
        return;
      }

      // Show "Suche Wordclock im Netzwerk" dialog
      showDialog<void>(
        context: context,
        barrierDismissible: false,
        builder:
            (ctx) => _buildProgressDialog(
              title: 'Suche WordClock im Netzwerk...',
              message: 'Suche nach der WordClock im Netzwerk...',
            ),
      );

      // Try to connect to ESP (10 second timeout)
      Future.microtask(() async {
        Uri? found = await esp.EspApi.waitForBase(
          overallTimeout: const Duration(seconds: 10),
        );

        if (!mounted) return;

        if (found == null) {
          // ESP not found - close search dialog and show error
          Navigator.of(context).pop();
          initialIsConnected = 0;
          setState(() {
            isConnected = 0;
            _espDiscoveryInProgress = false;
          });
          _showConnectionStatusDialog();
          return;
        }

        // ESP found - close search dialog, show "Lade Daten" dialog
        Navigator.of(context).pop();
        initialIsConnected = 1;
        setState(() => isConnected = 1);

        showDialog<void>(
          context: context,
          barrierDismissible: false,
          builder:
              (ctx) => _buildProgressDialog(
                title: 'Bitte warten',
                message: 'Einstellungen werden geladen...',
              ),
        );

        // Load data from ESP
        try {
          await _syncFromEspOnce();
        } catch (e) {
          debugPrint('[Startup] Daten-Laden fehlgeschlagen: $e');
          initialIsConnected = 0;
          setState(() => isConnected = 0);
        }

        if (mounted) {
          setState(() {
            _espDiscoveryInProgress = false;
          });
        }

        // Close loading dialog
        if (mounted) {
          Navigator.of(context).pop();
        }

        // Wait for UI to render data, then show status
        if (mounted) {
          WidgetsBinding.instance.addPostFrameCallback((_) {
            if (mounted) {
              WidgetsBinding.instance.addPostFrameCallback((_) {
                if (mounted) {
                  _showConnectionStatusDialog();
                }
              });
            }
          });
        }
      });
    });
  }

  // DEAKTIVIERT: Automatischer Logout nach Inaktivität
  // Timer? _inactivityTimer;
  //
  // void _resetInactivityTimer([PointerEvent? _]) {
  //   // any user interaction should clear the inactivity overlay immediately
  //   if (_inactivityUiOverlay) {
  //     setState(() {
  //       _inactivityUiOverlay = false;
  //     });
  //   }
  //   _inactivityTimer?.cancel();
  //   _inactivityTimer = Timer(const Duration(minutes: 3), () {
  //     // On inactivity -> mark disconnected, send parameters and show dialog
  //     setState(() {
  //       isConnected = 0;
  //       _inactivityUiOverlay = true;
  //     });
  //     try {
  //       sendParametersToESP();
  //     } catch (_) {}
  //     _showBlockingDialog(
  //       title: 'Inaktivität',
  //       message:
  //           'Sie waren länger als 3 Minuten inaktiv, daher wurde Ihre Verbindung zur WordClock getrennt.',
  //       buttonText: 'Erneut Verbinden',
  //       buttonBackgroundColor: Colors.blueGrey,
  //       buttonTextColor: Colors.white,
  //       onButton: () async {
  //         try {
  //           await getParametersFromESP();
  //         } catch (_) {}
  //         setState(() {
  //           isConnected =
  //               initialIsConnected >= 0 ? initialIsConnected : isConnected;
  //           if (!_startupConnectionError) {
  //             powerOn = 1;
  //             _inactivityUiOverlay = false;
  //           }
  //         });
  //         if (!_startupConnectionError)
  //           Navigator.of(context, rootNavigator: true).pop();
  //       },
  //     );
  //   });
  // }

  Future<void> _syncFromEspOnce() async {
    if (_communicationDisabled) {
      debugPrint('[ESP Sync] UI_ONLY_MODE active: sync skipped');
      return;
    }
    try {
      final base = await esp.EspApi.findBase();
      if (base == null) return;
      // Reaching the ESP is already proof of connectivity; mark both flags.
      initialIsConnected = 1;
      isConnected = 1;
      final data = await esp.EspApi.fetchParameters(base);

      debugPrint('========================');
      debugPrint('aktstunde: ${data['aktstunde']}');
      debugPrint('aktminute: ${data['aktminute']}');
      debugPrint('aktsekunde: ${data['aktsekunde']}');
      debugPrint('utcaktstunde: ${data['utcaktstunde']}');
      debugPrint('utcaktminute: ${data['utcaktminute']}');
      debugPrint('utcaktsekunde: ${data['utcaktsekunde']}');
      debugPrint('utcx: ${data['utcx']}');
      debugPrint('========================');

      if (!mounted) return;
      _hydratingFromEsp = true;
      setState(() {
        // Keep connection flags as connected regardless of remote field
        // contents to avoid the UI showing "Nicht verbunden" when the
        // ESP returns a stale flag.
        isConnected = 1;
        powerOn =
            (data['powerOn'] ?? powerOn) is int
                ? data['powerOn']
                : int.tryParse('${data['powerOn']}') ?? powerOn;
        loginsaved =
            (data['LoginSaved'] ?? data['loginSaved'] ?? loginsaved) is int
                ? (data['LoginSaved'] ?? data['loginSaved'])
                : int.tryParse('${data['LoginSaved'] ?? data['loginSaved']}') ??
                    loginsaved;
        ssid = (data['ssid'] as String?) ?? ssid;
        password = (data['password'] as String?) ?? password;
        brightness =
            (data['brightness'] is num)
                ? (data['brightness'] as num).toDouble()
                : double.tryParse('${data['brightness']}') ?? brightness;
        selectedColorRed = _intFrom(data['RGBValueRed'], selectedColorRed);
        selectedColorGreen = _intFrom(
          data['RGBValueGreen'],
          selectedColorGreen,
        );
        selectedColorBlue = _intFrom(data['RGBValueBlue'], selectedColorBlue);
        enableNightMode = _intFrom(data['EnableNightMode'], enableNightMode);
        displayOnStunden = _intFrom(data['displayOnStunden'], displayOnStunden);
        displayOnMinuten = _intFrom(data['displayOnMinuten'], displayOnMinuten);
        displayOffStunden = _intFrom(
          data['displayOffStunden'],
          displayOffStunden,
        );
        displayOffMinuten = _intFrom(
          data['displayOffMinuten'],
          displayOffMinuten,
        );
        alarmEnable = _intFrom(data['alarmEnable'], alarmEnable);
        alarmTimeStunden = _intFrom(data['alarmTimeStunden'], alarmTimeStunden);
        alarmTimeMinuten = _intFrom(data['alarmTimeMinuten'], alarmTimeMinuten);
        timerEnable = _intFrom(data['timerEnable'], timerEnable);
        timerDurationStunden = _intFrom(
          data['timerDurationStunden'],
          timerDurationStunden,
        );
        timerDurationMinuten = _intFrom(
          data['timerDurationMinuten'],
          timerDurationMinuten,
        );
        timerDurationSekunden = _intFrom(
          data['timerDurationSekunden'],
          timerDurationSekunden,
        );
        timerAusloesungStunden = _intFrom(
          data['timerAusloesungStunden'],
          timerAusloesungStunden,
        );
        timerAusloesungMinuten = _intFrom(
          data['timerAusloesungMinuten'],
          timerAusloesungMinuten,
        );
        timerAusloesungSekunden = _intFrom(
          data['timerAusloesungSekunden'],
          timerAusloesungSekunden,
        );
        offlineMode = _intFrom(data['offlineMode'], offlineMode);
        aktstunde = _intFrom(
          data['mezaktstunde'] ?? data['aktstunde'],
          aktstunde,
        );
        aktminute = _intFrom(
          data['mezaktminute'] ?? data['aktminute'],
          aktminute,
        );
        aktsekunde = _intFrom(
          data['mezaktsekunde'] ?? data['aktsekunde'],
          aktsekunde,
        );
        notificationEnable = _intFrom(
          data['notificationEnable'],
          notificationEnable,
        );
        newNotification = _intFrom(data['newNotification'], newNotification);
        // keep controllers in sync
        _ssidController.text = ssid;
        _passwordController.text = password;
        // notify
        brightnessNotifier?.value = brightness;
        colorNotifier?.value = Color.fromARGB(
          255,
          selectedColorRed,
          selectedColorGreen,
          selectedColorBlue,
        );
        // --- Set baseline for time and ALL OTHER PARAMS after ESP fetch ---
        _baseSsid = ssid;
        _basePassword = password;
        _baseBrightness = brightness;
        _baseSelectedColorRed = selectedColorRed;
        _baseSelectedColorGreen = selectedColorGreen;
        _baseSelectedColorBlue = selectedColorBlue;
        _baseEnableNightMode = enableNightMode;
        _baseDisplayOffStunden = displayOffStunden;
        _baseDisplayOffMinuten = displayOffMinuten;
        _baseDisplayOnStunden = displayOnStunden;
        _baseDisplayOnMinuten = displayOnMinuten;
        _baseAlarmEnable = alarmEnable;
        _baseAlarmTimeStunden = alarmTimeStunden;
        _baseAlarmTimeMinuten = alarmTimeMinuten;
        _baseTimerEnable = timerEnable;
        _baseTimerAusloesungStunden = timerAusloesungStunden;
        _baseTimerAusloesungMinuten = timerAusloesungMinuten;
        _baseTimerAusloesungSekunden = timerAusloesungSekunden;
        _baseTimerDurationStunden = timerDurationStunden;
        _baseTimerDurationMinuten = timerDurationMinuten;
        _baseTimerDurationSekunden = timerDurationSekunden;
        _baseOfflineMode = offlineMode;
        _baseNotificationEnable = notificationEnable;

        _baseAktstunde = aktstunde;
        _baseAktminute = aktminute;
        _baseAktsekunde = aktsekunde;
        newChanges = false; // no changes right after hydration
      });
      // Restart local increment timer from fetched time
      _restartAutoAktClockFromBase();
      _hydratingFromEsp = false;
    } catch (e) {
      debugPrint('Initial ESP sync failed: $e');
      _hydratingFromEsp = false;
    }
  }

  int _intFrom(dynamic v, int fallback) {
    if (v is int) return v;
    if (v is num) return v.toInt();
    final p = int.tryParse('$v');
    return p ?? fallback;
  }

  ButtonStyle _dialogPrimaryStyle() {
    return ElevatedButton.styleFrom(
      backgroundColor: Colors.blueGrey,
      foregroundColor: Colors.white,
      minimumSize: const Size(110, 40),
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
    );
  }

  ButtonStyle _dialogSecondaryStyle() {
    return OutlinedButton.styleFrom(
      foregroundColor: Colors.black87,
      minimumSize: const Size(110, 40),
      side: BorderSide(color: Colors.black26, width: 1),
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
    );
  }

  Widget _buildProgressDialog({
    required String title,
    required String message,
  }) {
    return WillPopScope(
      onWillPop: () async => false,
      child: ResponsiveDialog(
        child: AlertDialog(
          icon: const Icon(Icons.hourglass_top_rounded, color: Colors.blueGrey),
          title: Text(title),
          content: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              const CircularProgressIndicator(color: Colors.blueGrey),
              const SizedBox(height: 16),
              Text(message, textAlign: TextAlign.center),
            ],
          ),
        ),
      ),
    );
  }

  void _showBlockingDialog({
    required String title,
    required String message,
    required String buttonText,
    Color? buttonTextColor,
    Color? buttonBackgroundColor,
    required VoidCallback onButton,
  }) {
    // Use rootNavigator to ensure dialog is on top
    showDialog<void>(
      context: context,
      barrierDismissible: false,
      builder:
          (ctx) => ResponsiveDialog(
            child: AlertDialog(
              icon: const Icon(Icons.info_outline, color: Colors.blueGrey),
              title: Text(title),
              content: Text(message),
              actions: [
                ElevatedButton(
                  onPressed: onButton,
                  style: _dialogPrimaryStyle().copyWith(
                    backgroundColor:
                        buttonBackgroundColor != null
                            ? WidgetStatePropertyAll<Color?>(
                              buttonBackgroundColor,
                            )
                            : null,
                    foregroundColor:
                        buttonTextColor != null
                            ? WidgetStatePropertyAll<Color?>(buttonTextColor)
                            : null,
                  ),
                  child: Text(buttonText),
                ),
              ],
            ),
          ),
    );
  }

  Future<void> _showConnectionStatusDialog() async {
    if (_communicationDisabled) {
      debugPrint(
        '[Connection Dialog] UI_ONLY_MODE active: connection status dialog suppressed',
      );
      return;
    }
    // Use the connection state from startup (already determined during splash)
    final bool connected = initialIsConnected == 1 || isConnected == 1;
    showDialog<void>(
      context: context,
      barrierDismissible: connected, // Only dismissible if connected
      builder:
          (ctx) => WillPopScope(
            onWillPop:
                () async => connected, // Prevent back button if not connected
            child: ResponsiveDialog(
              child: AlertDialog(
                icon: Icon(
                  connected ? Icons.check_circle : Icons.error_outline,
                  color: connected ? Colors.green : Colors.orange,
                  size: 28,
                ),
                title: Text(connected ? 'Verbunden' : 'Nicht verbunden'),
                content: Text(
                  connected
                      ? 'Ihr Gerät hat die WordClock im Netzwerk gefunden und erfolgreich verbunden.\n\nSie können jetzt alle Einstellungen vornehmen.'
                      : 'Ihr Gerät konnte die WordClock im Netzwerk nicht finden.\n\nBitte stellen Sie sicher, dass Sie mit demselben WLAN verbunden sind wie die WordClock, oder verbinden Sie sich mit dem WordClock Access Point (SSID: "WordClock" und Passwort: "WordClock").\n\nSie müssen zuerst eine Verbindung herstellen, um die App zu nutzen.',
                ),
                actions: [
                  if (connected)
                    OutlinedButton(
                      style: _dialogSecondaryStyle(),
                      onPressed: () => Navigator.of(ctx).pop(),
                      child: const Text('Schließen'),
                    ),
                  if (!connected)
                    ElevatedButton(
                      style: _dialogPrimaryStyle(),
                      onPressed: () async {
                        // Close current status dialog
                        Navigator.of(ctx).pop();

                        if (mounted) {
                          setState(() {
                            _espDiscoveryInProgress = true;
                          });
                        }

                        // Show searching dialog
                        showDialog<void>(
                          context: context,
                          barrierDismissible: false,
                          builder:
                              (searchCtx) => _buildProgressDialog(
                                title: 'Suche WordClock im Netzwerk...',
                                message:
                                    'Suche nach der WordClock im Netzwerk (max. 20 Sekunden)...',
                              ),
                        );

                        // Perform a 20s discovery attempt
                        // Nur als verbunden markieren wenn ALLE Schritte erfolgreich sind:
                        // 1. ESP gefunden
                        // 2. Daten vom ESP geladen
                        // 3. UI die Daten darstellt
                        Uri? found;
                        bool dataLoadedSuccessfully = false;
                        try {
                          found = await esp.EspApi.waitForBase(
                            overallTimeout: const Duration(seconds: 20),
                          );
                          if (found != null) {
                            // ESP gefunden - jetzt Daten laden
                            try {
                              await _syncFromEspOnce();
                              dataLoadedSuccessfully = true;
                            } catch (e) {
                              debugPrint(
                                '[Retry] Daten-Laden fehlgeschlagen: $e',
                              );
                              dataLoadedSuccessfully = false;
                            }

                            // Nur als verbunden markieren wenn Daten erfolgreich geladen wurden
                            if (dataLoadedSuccessfully) {
                              initialIsConnected = 1;
                              if (mounted) setState(() => isConnected = 1);
                            } else {
                              initialIsConnected = 0;
                              if (mounted) setState(() => isConnected = 0);
                            }
                          } else {
                            initialIsConnected = 0;
                            if (mounted) setState(() => isConnected = 0);
                          }
                        } catch (_) {
                          initialIsConnected = 0;
                          if (mounted) setState(() => isConnected = 0);
                        }

                        if (mounted) {
                          setState(() {
                            _espDiscoveryInProgress = false;
                          });
                        }

                        // Close searching dialog
                        if (mounted) {
                          Navigator.of(context, rootNavigator: true).pop();
                        }

                        // Wait for UI to render the ESP data before showing status dialog
                        if (mounted) {
                          WidgetsBinding.instance.addPostFrameCallback((_) {
                            if (mounted) {
                              WidgetsBinding.instance.addPostFrameCallback((_) {
                                if (mounted) {
                                  _showConnectionStatusDialog();
                                }
                              });
                            }
                          });
                        }
                      },
                      child: const Text('Erneut versuchen'),
                    ),
                ],
              ),
            ),
          ),
    );
  }

  void _colorNotifierListener() {
    if (_hydratingFromEsp)
      return; // frisch geladene Werte nicht erneut skalieren
    final c =
        colorNotifier?.value ??
        Color.fromARGB(
          255,
          selectedColorRed,
          selectedColorGreen,
          selectedColorBlue,
        );

    // Write the raw RGB values; brightness is sent separately.
    _applyBrightnessToCanonical(c, 0);
    _printVisualVars('color-notifier');
    // Keep `newChanges` up-to-date when the visual parameters change.
    // We avoid forcing a rebuild unless the `newChanges` flag actually
    // toggles to reduce unnecessary work.
    _updateNewChanges();
  }

  void _brightnessNotifierListener() {
    if (_hydratingFromEsp) return; // während Hydration keine Doppel-Skalierung
    // keep canonical brightness in sync with the visual card's notifier.
    // Intentionally do not call setState here to avoid rebuilding the
    // whole scaffold on every slider movement; children reading the
    // notifier will update locally. We only update the stored value so
    // other logic (e.g. color scaling) can read the current brightness.
    brightness = brightnessNotifier?.value ?? brightness;
    _printVisualVars('brightness-notifier');
    // Brightness changed -> update the newChanges flag as well.
    _updateNewChanges();
  }

  // Return true when any of the tracked fields differ from their default
  // values. This is used to decide whether the UI should show the
  // "unsaved changes" state (`newChanges`).
  bool _computeNewChanges() {
    // Compare current values against the last confirmed (baseline) values.

    // Check offlineMode first - this is the primary change we care about
    if (offlineMode != _baseOfflineMode) return true;

    // When entering offline mode (offlineMode = 1), SSID/password are auto-cleared
    // as a side effect. Only check them in normal mode (offlineMode = 0).
    if (offlineMode == 0) {
      if (ssid != _baseSsid) return true;
      if (password != _basePassword) return true;
    }

    if ((brightness - _baseBrightness).abs() > 0.01) return true;
    if (selectedColorRed != _baseSelectedColorRed) return true;
    if (selectedColorGreen != _baseSelectedColorGreen) return true;
    if (selectedColorBlue != _baseSelectedColorBlue) return true;
    if (enableNightMode != _baseEnableNightMode) return true;
    // Only treat the automation on/off times as a change when the
    // night mode/automation is enabled. If automation is disabled we
    // ignore the time fields so they don't trigger the 'Übernehmen'
    // indicator by themselves.
    if (enableNightMode == 1) {
      if (displayOffStunden != _baseDisplayOffStunden) return true;
      if (displayOffMinuten != _baseDisplayOffMinuten) return true;
      if (displayOnStunden != _baseDisplayOnStunden) return true;
      if (displayOnMinuten != _baseDisplayOnMinuten) return true;
    }
    if (alarmEnable != _baseAlarmEnable) return true;
    if (notificationEnable != _baseNotificationEnable) return true;
    return false;
  }

  // Update `newChanges` and call setState only when the boolean actually
  // changes to avoid redundant rebuilds.
  void _updateNewChanges() {
    final bool changed = _computeNewChanges();
    if (newChanges != changed) {
      setState(() {
        newChanges = changed;
      });
    }
  }

  int _toClockSeconds(int h, int m, int s) {
    final int hh = h.clamp(0, 23).toInt();
    final int mm = m.clamp(0, 59).toInt();
    final int ss = s.clamp(0, 59).toInt();
    return (hh * 3600) + (mm * 60) + ss;
  }

  void _updateAutoAktFromAnchor() {
    final DateTime? anchor = _autoAktAnchor;
    if (anchor == null) return;

    final int elapsed = DateTime.now().difference(anchor).inSeconds;
    final int total = (_autoAktStartSeconds + elapsed) % (24 * 3600);

    // Zeitzonen-Offset des Smartphones addieren, um von UTC auf lokale Zeit zu kommen
    final int offsetHours = DateTime.now().timeZoneOffset.inHours;

    autoAktstunde = ((total ~/ 3600)) % 24;
    autoAktminute = (total % 3600) ~/ 60;
    autoAktsekunde = total % 60;

    // Notifier aktualisieren für Preview-Refresh
    if (_autoAktHourNotifier.value != autoAktstunde) {
      _autoAktHourNotifier.value = autoAktstunde;
    }
    if (_autoAktMinuteNotifier.value != autoAktminute) {
      _autoAktMinuteNotifier.value = autoAktminute;
    }

    final int mod5 = autoAktminute % 5;
    if (_autoAktMinuteMod5Notifier.value != mod5) {
      _autoAktMinuteMod5Notifier.value = mod5;
    }
  }

  void _restartAutoAktClockFromBase() {
    _autoAktStartSeconds = _toClockSeconds(aktstunde, aktminute, aktsekunde);
    _autoAktAnchor = DateTime.now();
    _updateAutoAktFromAnchor();

    _autoAktTicker?.cancel();
    _autoAktTicker = Timer.periodic(const Duration(seconds: 1), (_) {
      _updateAutoAktFromAnchor();
    });
  }

  // Callbacks für Alarm/Timer Trigger States
  void _onAlarmFinished(bool finished) {
    setState(() {
      alarmFinished = finished;
    });
  }

  void _onTimerFinished(bool finished) {
    setState(() {
      timerFinished = finished;
    });
  }

  void _applyBrightnessToCanonical(Color c, double _) {
    // Send raw RGB values to the ESP; brightness is handled via its own field.
    selectedColorRed = c.red.clamp(0, 255).toInt();
    selectedColorGreen = c.green.clamp(0, 255).toInt();
    selectedColorBlue = c.blue.clamp(0, 255).toInt();
  }

  // Centralized sender: shows a loading dialog while waiting for the ESP to
  // confirm receipt (HTTP 200/204). Gives up after 20 seconds and shows an
  // error dialog.
  void sendParametersToESP({
    bool showFeedback = true,
    VoidCallback? onSuccess,
    bool forceRestart = false, // Force restart popup after success
  }) {
    if (_communicationDisabled) {
      debugPrint(
        '[ESP Send] UI_ONLY_MODE active: skipping send and suppressing dialogs',
      );
      onSuccess?.call();
      return;
    }
    if (_sendingToEsp) return; // drop concurrent requests
    _sendingToEsp = true;
    unawaited(
      _sendParametersToEspWithUi(
        showFeedback: showFeedback,
        onSuccess: onSuccess,
        forceRestart: forceRestart,
      ),
    );
  }

  Future<void> _sendParametersToEspWithUi({
    required bool showFeedback,
    required bool forceRestart,
    VoidCallback? onSuccess,
  }) async {
    bool dialogOpen = false;
    bool requestComplete = false;

    // Restart popup should only appear on explicit triggers:
    // - Verbinden/Trennen (forceRestart)
    // - Offline-Mode toggle from 0 -> 1 while credentials existed (SSID not empty)
    final bool offlineModeRequiresRestart =
        _baseOfflineMode == 0 &&
        offlineMode == 1 &&
        (_baseSsid.isNotEmpty || ssid.isNotEmpty);

    try {
      // Standard-Timeout: 20s, bei erneutem Versuch 40s
      final int timeoutSeconds = showFeedback ? 20 : 40;
      final requestFuture = _pushParametersToEspOnce(
        customTimeout: Duration(seconds: timeoutSeconds),
      ).timeout(Duration(seconds: timeoutSeconds), onTimeout: () => false);

      // Show dialog only if request takes longer than 0.5 seconds
      if (showFeedback && mounted) {
        Future.delayed(const Duration(milliseconds: 500), () {
          if (!requestComplete && mounted) {
            try {
              showDialog<void>(
                context: context,
                barrierDismissible: false,
                builder:
                    (ctx) => ResponsiveDialog(
                      child: _buildProgressDialog(
                        title: 'Bitte warten',
                        message: 'Sende Daten zur WordClock...',
                      ),
                    ),
              );
              dialogOpen = true;
            } catch (e) {
              debugPrint('sendParametersToESP dialog failed: $e');
            }
          }
        });
      }

      // Wait for ESP response
      bool success = false;
      try {
        success = await requestFuture;
      } catch (e) {
        debugPrint('sendParametersToESP error: $e');
        success = false;
      } finally {
        requestComplete = true;
      }

      // Close loading dialog if it was opened
      if (dialogOpen && mounted) {
        Navigator.of(context, rootNavigator: true).pop();
        dialogOpen = false;
        // Small delay to let the dialog close before showing next dialog
        await Future.delayed(const Duration(milliseconds: 200));
      }

      // Determine if restart is needed
      final bool needsRestart = forceRestart || offlineModeRequiresRestart;

      // Show error dialog if failed
      if (!success && showFeedback && mounted) {
        showDialog<void>(
          context: context,
          barrierDismissible: false,
          builder:
              (ctx) => ResponsiveDialog(
                child: AlertDialog(
                  icon: const Icon(Icons.error_outline, color: Colors.orange),
                  title: const Text('Verbindung fehlgeschlagen'),
                  content: const Text(
                    'Leider konnte sich die WordClock nicht mit dem angegebenen Netzwerk verbinden.\n\n'
                    'Überprüfen Sie die Dateneingabe und versuchen Sie es erneut.',
                  ),
                  actions: [
                    OutlinedButton(
                      style: _dialogSecondaryStyle(),
                      onPressed: () => Navigator.of(ctx).pop(),
                      child: const Text('Schließen'),
                    ),
                    ElevatedButton(
                      style: _dialogPrimaryStyle(),
                      onPressed: () async {
                        Navigator.of(ctx).pop();
                        // Zeige erneut den Lade-Dialog beim erneuten Versuch
                        _sendingToEsp = true;
                        sendParametersToESP(
                          showFeedback: true,
                          forceRestart: forceRestart,
                          onSuccess: onSuccess,
                        );
                      },
                      child: const Text('Erneut versuchen'),
                    ),
                  ],
                ),
              ),
        );
      }

      // Handle success: call callback and potentially show restart dialog
      if (success && mounted) {
        // Call success callback to update baselines
        onSuccess?.call();

        // After success, show restart dialog if needed
        if (needsRestart && showFeedback) {
          showDialog<void>(
            context: context,
            barrierDismissible: false,
            builder:
                (ctx) => ResponsiveDialog(
                  child: WillPopScope(
                    onWillPop: () async => false,
                    child: AlertDialog(
                      icon: const Icon(
                        Icons.check_circle_outline,
                        color: Colors.green,
                      ),
                      title: const Text('Erfolgreich verbunden'),
                      content: const Text(
                        'Die WordClock hat sich erfolgreich mit dem angegebenen Netzwerk verbunden.\n\n'
                        'Bitte verbinden Sie sich mit dem eingegebenen WLAN und starten Sie die App oder Website neu.',
                      ),
                      actions: [
                        ElevatedButton(
                          style: _dialogPrimaryStyle(),
                          onPressed: () {
                            Navigator.of(ctx).pop();
                            // On Windows: just close the app
                            if (Theme.of(ctx).platform ==
                                TargetPlatform.windows) {
                              quitApp();
                            } else {
                              _restartApp();
                            }
                          },
                          child: const Text('Jetzt neu starten'),
                        ),
                      ],
                    ),
                  ),
                ),
          );
        }
      }
    } finally {
      // Ensure dialog is closed and flag is reset
      if (dialogOpen && mounted) {
        try {
          Navigator.of(context, rootNavigator: true).pop();
        } catch (e) {
          debugPrint('Error closing dialog: $e');
        }
      }
      _sendingToEsp = false;
    }
  }

  void _restartApp() {
    restartApp();
  }

  Future<bool> _pushParametersToEspOnce({Duration? customTimeout}) async {
    if (_communicationDisabled) {
      debugPrint(
        '[ESP Send] UI_ONLY_MODE active: _pushParametersToEspOnce skipped',
      );
      return true;
    }
    try {
      // Limit discovery per call so the overall wait stays within timeout.
      final base = await esp.EspApi.findBase(
        discoveryTimeout: const Duration(seconds: 3),
      ).timeout(
        customTimeout ?? const Duration(seconds: 10),
        onTimeout: () => null,
      );

      if (base == null) {
        debugPrint('sendParametersToESP: ESP not found');
        return false;
      }

      // If we can reach the ESP, treat it as connected locally.
      initialIsConnected = 1;
      isConnected = 1;

      // Capture the current timestamp immediately before sending
      final now = DateTime.now().millisecondsSinceEpoch;

      // Pending, unbestätigte Notification-Änderungen sollen nicht
      // unabsichtlich mitgeschickt werden (nur via Apply). Deshalb
      // wird während offener Änderungen der bestätigte Baseline-Wert
      // verwendet.
      final int effectiveNotificationEnable =
          (notificationEnable != _baseNotificationEnable && newChanges)
              ? _baseNotificationEnable
              : notificationEnable;

      final Map<String, String> fields = {
        'powerOn': powerOn.toString(),
        'isConnected': isConnected.toString(),
        'loginSaved': loginsaved.toString(),
        'ssid': ssid,
        'password': password,
        'brightness': brightness.toString(),
        // map UI color into ESP RGB fields
        'RGBValueRed': selectedColorRed.toString(),
        'RGBValueGreen': selectedColorGreen.toString(),
        'RGBValueBlue': selectedColorBlue.toString(),
        'EnableNightMode': enableNightMode.toString(),
        'displayOnStunden': displayOnStunden.toString(),
        'displayOnMinuten': displayOnMinuten.toString(),
        'displayOffStunden': displayOffStunden.toString(),
        'displayOffMinuten': displayOffMinuten.toString(),
        'alarmEnable': alarmEnable.toString(),
        'alarmTimeStunden': alarmTimeStunden.toString(),
        'alarmTimeMinuten': alarmTimeMinuten.toString(),
        'timerEnable': timerEnable.toString(),
        'timerDurationStunden': timerDurationStunden.toString(),
        'timerDurationMinuten': timerDurationMinuten.toString(),
        'timerDurationSekunden': timerDurationSekunden.toString(),
        'timerAusloesungStunden': timerAusloesungStunden.toString(),
        'timerAusloesungMinuten': timerAusloesungMinuten.toString(),
        'timerAusloesungSekunden': timerAusloesungSekunden.toString(),
        'offlineMode': offlineMode.toString(),
        'aktstunde': aktstunde.toString(),
        'aktminute': aktminute.toString(),
        'aktsekunde': aktsekunde.toString(),
        'sendTimeMillis': now.toString(),
        'notificationEnable': effectiveNotificationEnable.toString(),
        'newNotification': newNotification.toString(),
      };

      final ok = await esp.EspApi.sendParameters(base, fields);
      if (!ok) debugPrint('sendParametersToESP: POST failed');
      return ok;
    } catch (e) {
      debugPrint('sendParametersToESP error: $e');
      return false;
    }
  }

  @override
  void dispose() {
    // stop observing lifecycle changes
    WidgetsBinding.instance.removeObserver(this);
    _autoAktTicker?.cancel();
    _autoAktTicker = null;
    _autoAktHourNotifier.dispose();
    _autoAktMinuteNotifier.dispose();
    _autoAktMinuteMod5Notifier.dispose();
    // remove our listeners and dispose the notifiers we created
    colorNotifier?.removeListener(_colorNotifierListener);
    colorNotifier?.dispose();
    brightnessNotifier?.removeListener(_brightnessNotifierListener);
    brightnessNotifier?.dispose();
    // dispose text controllers
    _ssidController.dispose();
    _passwordController.dispose();
    // _inactivityTimer?.cancel();
    super.dispose();
  }

  @override
  void didChangeAppLifecycleState(AppLifecycleState state) {
    // When the app is backgrounded/closed we should cancel the timer and
    // clear the canonical timer fields so the device doesn't keep waiting
    // for a timer that the user can no longer control from the UI.
    if (state == AppLifecycleState.paused ||
        state == AppLifecycleState.detached) {
      debugPrint('App lifecycle: $state — clearing timer state');
      _autoAktTicker?.cancel();
      _autoAktTicker = null;
      setState(() {
        timerEnable = 0;
        timerDurationStunden = 0;
        timerDurationMinuten = 0;
        timerDurationSekunden = 0;
        _expectingInitialTimerDuration = false;
      });
    } else if (state == AppLifecycleState.resumed) {
      _restartAutoAktClockFromBase();
    }
  }

  void _printVisualVars([String when = '']) {
    debugPrint(
      'Visual params${when.isNotEmpty ? ' ($when)' : ''}: '
      'color=($selectedColorRed, $selectedColorGreen, $selectedColorBlue), '
      'brightness=${brightness.toStringAsFixed(1)}%',
    );
  }

  @override
  void setState(VoidCallback fn) {
    // weiterhin normales setState ausführen, danach die aktuellen Werte ausgeben
    super.setState(() {
      fn();
    });
    // Avoid spamming the debug console during layout/resize; only print in
    // debug mode and keep it lightweight.
    if (kDebugMode) {
      _printVisualVars('after setState');
    }
  }

  // Helper to safely build an individual card. If the card's build throws
  // an exception, return a visible error placeholder instead of letting the
  // exception take down the whole settings page.
  Widget _safeCard(Widget Function() builder, {String? label}) {
    try {
      return builder();
    } catch (e, st) {
      final tag = label ?? 'Card';
      debugPrint('Error building $tag: $e\n$st');
      return Card(
        color: Colors.red.shade50,
        child: ListTile(
          leading: const Icon(Icons.error, color: Colors.red),
          title: Text('Fehler in $tag'),
          subtitle: Text(e.toString()),
        ),
      );
    }
  }

  Widget build(BuildContext context) {
    // decide wide layout early for AppBar buttons
    final bool wideAtAppBar = MediaQuery.of(context).size.width >= 800;
    final bool isPortraitScreen =
        MediaQuery.of(context).orientation == Orientation.portrait;

    const double appBarButtonHeight = 36.0;
    Widget labeledButton(
      IconData icon,
      String label,
      VoidCallback onPressed, {
      bool active = false,
    }) {
      return OutlinedButton.icon(
        onPressed: onPressed,
        icon: Icon(
          icon,
          color:
              icon == Icons.check
                  ? Colors.black
                  : (active ? Colors.red : Colors.green),
          size: 20,
        ),
        label: Text(label, style: const TextStyle(color: Colors.black87)),
        style: OutlinedButton.styleFrom(
          minimumSize: const Size(64, appBarButtonHeight),
          side: BorderSide(color: Colors.grey.shade300, width: 1),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(10),
          ),
          padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 0),
          backgroundColor: Colors.white,
          foregroundColor: Colors.black87,
        ),
      );
    }

    return Scaffold(
      backgroundColor:
          _previewPainted
              ? Colors.white
              : const Color.fromARGB(255, 12, 12, 12),
      appBar: AppBar(
        leadingWidth: wideAtAppBar ? 150 : 50,
        leading:
            wideAtAppBar
                ? (newChanges
                    ? Padding(
                      padding: const EdgeInsets.only(left: 12.0),
                      child: Center(
                        child: SizedBox(
                          height: appBarButtonHeight,
                          child: labeledButton(Icons.check, 'Übernehmen', () {
                            // Read entered SSID/password from the connections card
                            final enteredSsid = _ssidController.text.trim();
                            final enteredPassword = _passwordController.text;
                            // Decide behavior based on inputs and offline mode
                            if (enteredSsid.isNotEmpty &&
                                enteredSsid.toLowerCase() != 'esp') {
                              // New credentials → disable offline mode
                              offlineMode = 0;
                              ssid = enteredSsid;
                              password = enteredPassword;
                            } else {
                              // No new credentials or AP SSID; if offline mode is on, clear creds
                              if (offlineMode == 1) {
                                ssid = '';
                                password = '';
                                _ssidController.clear();
                                _passwordController.clear();
                              } else {
                                ssid = enteredSsid;
                                password = enteredPassword;
                              }
                            }
                            // Print all current settings to the debug console
                            debugPrint('Apply pressed -> current settings:');
                            debugPrint('ssid=$ssid');
                            debugPrint('password=$password');
                            debugPrint(
                              'brightness=${brightness.toStringAsFixed(2)}',
                            );
                            debugPrint('selectedColorRed=$selectedColorRed');
                            debugPrint(
                              'selectedColorGreen=$selectedColorGreen',
                            );
                            debugPrint('selectedColorBlue=$selectedColorBlue');
                            debugPrint('enableNightMode=$enableNightMode');
                            debugPrint('displayOffStunden=$displayOffStunden');
                            debugPrint('displayOffMinuten=$displayOffMinuten');
                            debugPrint('displayOnStunden=$displayOnStunden');
                            debugPrint('displayOnMinuten=$displayOnMinuten');
                            debugPrint('alarmEnable=$alarmEnable');
                            debugPrint('alarmTimeStunden=$alarmTimeStunden');
                            debugPrint('alarmTimeMinuten=$alarmTimeMinuten');
                            debugPrint('offlineMode=$offlineMode');
                            debugPrint('aktsekunde=$aktsekunde');
                            debugPrint('aktminute=$aktminute');
                            debugPrint('aktstunde=$aktstunde');
                            debugPrint(
                              'notificationEnable=$notificationEnable',
                            );
                            if (notificationEnable == 0 &&
                                newNotification != 0) {
                              newNotification = 0;
                            }
                            // Update baseline snapshot so these values become the
                            // confirmed defaults; hide the Apply button until they
                            // change again.
                            setState(() {
                              newChanges = false;
                            });
                            sendParametersToESP(
                              onSuccess: () {
                                setState(() {
                                  // If offline mode is enabled, treat like disconnect
                                  if (offlineMode == 1) {
                                    loginsaved = 0;
                                    _baseSsid = '';
                                    _basePassword = '';
                                  } else {
                                    // Mark the entered SSID/password as confirmed
                                    _baseSsid = ssid;
                                    _basePassword = password;
                                    loginsaved =
                                        1; // consider connection confirmed now
                                  }
                                  _baseBrightness = brightness;
                                  _baseSelectedColorRed = selectedColorRed;
                                  _baseSelectedColorGreen = selectedColorGreen;
                                  _baseSelectedColorBlue = selectedColorBlue;
                                  _baseEnableNightMode = enableNightMode;
                                  _baseDisplayOffStunden = displayOffStunden;
                                  _baseDisplayOffMinuten = displayOffMinuten;
                                  _baseDisplayOnStunden = displayOnStunden;
                                  _baseDisplayOnMinuten = displayOnMinuten;
                                  _baseAlarmEnable = alarmEnable;
                                  _baseAlarmTimeStunden = alarmTimeStunden;
                                  _baseAlarmTimeMinuten = alarmTimeMinuten;
                                  _baseOfflineMode = offlineMode;
                                  _baseNotificationEnable = notificationEnable;
                                });
                              },
                            );
                            // keep prior behaviour (close if possible)
                            Navigator.maybePop(context);
                          }),
                        ),
                      ),
                    )
                    : const SizedBox.shrink())
                : (newChanges
                    ? IconButton(
                      padding: EdgeInsets.zero,
                      icon: const Icon(
                        Icons.check,
                        size: 25.0,
                        color: Colors.black,
                      ),
                      onPressed: () {
                        // Read entered SSID/password from the connections card
                        final enteredSsid = _ssidController.text.trim();
                        final enteredPassword = _passwordController.text;
                        // Decide behavior based on inputs and offline mode
                        if (enteredSsid.isNotEmpty &&
                            enteredSsid.toLowerCase() != 'esp') {
                          // New credentials → disable offline mode
                          offlineMode = 0;
                          ssid = enteredSsid;
                          password = enteredPassword;
                        } else {
                          // No new credentials or AP SSID; if offline mode is on, clear creds
                          if (offlineMode == 1) {
                            ssid = '';
                            password = '';
                            _ssidController.clear();
                            _passwordController.clear();
                          } else {
                            ssid = enteredSsid;
                            password = enteredPassword;
                          }
                        }
                        debugPrint('Apply pressed -> current settings:');
                        debugPrint('ssid=$ssid');
                        debugPrint('password=$password');
                        debugPrint(
                          'brightness=${brightness.toStringAsFixed(2)}',
                        );
                        debugPrint('selectedColorRed=$selectedColorRed');
                        debugPrint('selectedColorGreen=$selectedColorGreen');
                        debugPrint('selectedColorBlue=$selectedColorBlue');
                        debugPrint('enableNightMode=$enableNightMode');
                        debugPrint('displayOffStunden=$displayOffStunden');
                        debugPrint('displayOffMinuten=$displayOffMinuten');
                        debugPrint('displayOnStunden=$displayOnStunden');
                        debugPrint('displayOnMinuten=$displayOnMinuten');
                        debugPrint('alarmEnable=$alarmEnable');
                        debugPrint('alarmTimeStunden=$alarmTimeStunden');
                        debugPrint('alarmTimeMinuten=$alarmTimeMinuten');
                        debugPrint('offlineMode=$offlineMode');
                        debugPrint('aktsekunde=$aktsekunde');
                        debugPrint('aktminute=$aktminute');
                        debugPrint('aktstunde=$aktstunde');
                        debugPrint('notificationEnable=$notificationEnable');
                        if (notificationEnable == 0 && newNotification != 0) {
                          newNotification = 0;
                        }
                        setState(() {
                          newChanges = false;
                        });
                        sendParametersToESP(
                          onSuccess: () {
                            setState(() {
                              // If offline mode is enabled, treat like disconnect
                              if (offlineMode == 1) {
                                loginsaved = 0;
                                _baseSsid = '';
                                _basePassword = '';
                              } else {
                                // Mark the entered SSID/password as confirmed
                                _baseSsid = ssid;
                                _basePassword = password;
                                loginsaved =
                                    1; // consider connection confirmed now
                              }
                              _baseBrightness = brightness;
                              _baseSelectedColorRed = selectedColorRed;
                              _baseSelectedColorGreen = selectedColorGreen;
                              _baseSelectedColorBlue = selectedColorBlue;
                              _baseEnableNightMode = enableNightMode;
                              _baseDisplayOffStunden = displayOffStunden;
                              _baseDisplayOffMinuten = displayOffMinuten;
                              _baseDisplayOnStunden = displayOnStunden;
                              _baseDisplayOnMinuten = displayOnMinuten;
                              _baseAlarmEnable = alarmEnable;
                              _baseAlarmTimeStunden = alarmTimeStunden;
                              _baseAlarmTimeMinuten = alarmTimeMinuten;
                              _baseOfflineMode = offlineMode;
                              _baseNotificationEnable = notificationEnable;
                            });
                          },
                        );
                        Navigator.maybePop(context);
                      },
                    )
                    : null),
        title: const Text(
          'WORDCLOCK',
          style: TextStyle(
            fontWeight: FontWeight.bold,
            color: Colors.black87,
            fontSize: 20.0,
          ),
        ),
        centerTitle: true,
        backgroundColor:
            _previewPainted
                ? Colors.white
                : const Color.fromARGB(255, 12, 12, 12),
        elevation: 0,
        actions:
            wideAtAppBar
                ? [
                  Padding(
                    padding: const EdgeInsets.only(right: 12.0),
                    child: Center(
                      child: SizedBox(
                        height: appBarButtonHeight,
                        child: labeledButton(
                          Icons.power_settings_new,
                          (powerOn == 1) ? 'Ausschalten' : 'Einschalten',
                          () {
                            setState(() => powerOn = (powerOn == 1) ? 0 : 1);
                            // Send immediately without requiring "Übernehmen"
                            sendParametersToESP();
                          },
                          active: powerOn == 1,
                        ),
                      ),
                    ),
                  ),
                ]
                : [
                  SizedBox(
                    width: 50,
                    child: IconButton(
                      padding: EdgeInsets.zero,
                      onPressed: () {
                        setState(() => powerOn = (powerOn == 1) ? 0 : 1);
                        // Send immediately without requiring "Übernehmen"
                        sendParametersToESP();
                      },
                      icon: AnimatedSwitcher(
                        duration: const Duration(milliseconds: 200),
                        transitionBuilder:
                            (child, anim) =>
                                FadeTransition(opacity: anim, child: child),
                        child: Icon(
                          Icons.power_settings_new,
                          key: ValueKey<int>(powerOn),
                          color: (powerOn == 1) ? Colors.red : Colors.green,
                          size: 25.0,
                        ),
                      ),
                    ),
                  ),
                ],
      ),
      body: SafeArea(
        child: Listener(
          // DEAKTIVIERT: Inactivity-Timer
          // onPointerDown: _resetInactivityTimer,
          behavior: HitTestBehavior.translucent,
          child: LayoutBuilder(
            builder: (context, constraints) {
              // Mindestbreite für Windows wie Web-Version
              final bool isWindows =
                  Theme.of(context).platform == TargetPlatform.windows;
              final double minWidth = 800.0;
              final BoxConstraints effectiveConstraints =
                  isWindows
                      ? constraints.copyWith(
                        minWidth:
                            constraints.minWidth < minWidth
                                ? minWidth
                                : constraints.minWidth,
                      )
                      : constraints;

              // Ab hier überall effectiveConstraints statt constraints verwenden!
              // Layout-Entscheidung nach Orientierung:
              // Hochkant -> Bild über den Cards, Querformat -> Bild neben den Cards.
              final bool isPortrait =
                  effectiveConstraints.maxHeight >
                  effectiveConstraints.maxWidth;
              const double minLandscapeSideBySideWidth = 800.0;
              final bool hasEnoughWidthForSideBySide =
                  effectiveConstraints.maxWidth >= minLandscapeSideBySideWidth;
              final bool sideBySide =
                  !isPortrait && hasEnoughWidthForSideBySide;

              final bool wide = effectiveConstraints.maxWidth >= 800;
              final double imageMinSide = wide ? 200.0 : 120.0;
              final double imageMaxSide = wide ? 475.0 : 342.0;

              // horizontal gutter inside each column (left/right)
              const double columnHorizontalPadding = 12.0;
              // total width reserved for the divider area between columns. Make this
              // smaller so the visible line isn't far away from the content.
              const double verticalDividerWidth = 12.0;

              // Bild-Widget (verwendet die berechnete side)
              // Bild-Widget (verwendet die berechnete side)
              // Shows a colored rectangle behind the preview image. The
              // rectangle has exactly the same size (`side`) so it remains
              // aligned when `side` changes. The color uses the color selected
              // in the VisualisationCard when available (via `colorNotifier`),
              // otherwise falls back to the canonical RGB ints.
              Widget imageBox(double side) {
                Color _applyPreviewBrightness(Color baseColor, double value) {
                  final double n = (value.clamp(0.0, 100.0) as double) / 100.0;

                  if (n <= 0.0) {
                    return const Color.fromARGB(255, 0, 0, 0);
                  }

                  // 10%..100% should look like the previous 50%..100% range.
                  // For 0%..10% we ramp quickly up to that same level.
                  final double remappedN =
                      n < 0.10
                          ? (n / 0.10) * 0.50
                          : 0.50 + ((n - 0.10) / 0.90) * 0.50;

                  final double t = math.pow(remappedN, 0.75).toDouble();
                  final double brightness = 0.25 + (0.75 * t);

                  return Color.fromARGB(
                    baseColor.alpha,
                    (baseColor.red * brightness).round().clamp(0, 255),
                    (baseColor.green * brightness).round().clamp(0, 255),
                    (baseColor.blue * brightness).round().clamp(0, 255),
                  );
                }

                // Each rectangle stores its position and size in normalized
                // coordinates so the same layout scales with the preview.
                const List<_PreviewZone> previewZones = [
                  // Minute oben links
                  _PreviewZone(
                    id: 'zone_1',
                    left: 0.0,
                    top: 0.0,
                    width: 0.1,
                    height: 0.1,
                  ),
                  // Minute oben rechts
                  _PreviewZone(
                    id: 'zone_2',
                    left: 0.9,
                    top: 0.0,
                    width: 0.1,
                    height: 0.1,
                  ),
                  // Minute unten links
                  _PreviewZone(
                    id: 'zone_3',
                    left: 0.0,
                    top: 0.9,
                    width: 0.1,
                    height: 0.1,
                  ),
                  // Minute unten rechts
                  _PreviewZone(
                    id: 'zone_4',
                    left: 0.9,
                    top: 0.9,
                    width: 0.1,
                    height: 0.1,
                  ),
                  // ES
                  _PreviewZone(
                    id: 'zone_5',
                    left: 0.10,
                    top: 0.1,
                    width: 0.15,
                    height: 0.1,
                  ),
                  // IST
                  _PreviewZone(
                    id: 'zone_6',
                    left: 0.35,
                    top: 0.1,
                    width: 0.20,
                    height: 0.11,
                  ),
                  // FÜNF
                  _PreviewZone(
                    id: 'zone_7',
                    left: 0.60,
                    top: 0.1,
                    width: 0.26,
                    height: 0.11,
                  ),
                  // ZEHN
                  _PreviewZone(
                    id: 'zone_8',
                    left: 0.1,
                    top: 0.2,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // ZWANZIG
                  _PreviewZone(
                    id: 'zone_9',
                    left: 0.4,
                    top: 0.2,
                    width: 0.45,
                    height: 0.07,
                  ),
                  // DREI
                  _PreviewZone(
                    id: 'zone_10',
                    left: 0.1,
                    top: 0.3,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // VIERTEL
                  _PreviewZone(
                    id: 'zone_11',
                    left: 0.4,
                    top: 0.3,
                    width: 0.45,
                    height: 0.07,
                  ),
                  // NACH
                  _PreviewZone(
                    id: 'zone_12',
                    left: 0.24,
                    top: 0.35,
                    width: 0.28,
                    height: 0.07,
                  ),
                  // VOR
                  _PreviewZone(
                    id: 'zone_13',
                    left: 0.54,
                    top: 0.35,
                    width: 0.2,
                    height: 0.07,
                  ),
                  // HALB
                  _PreviewZone(
                    id: 'zone_14',
                    left: 0.1,
                    top: 0.42,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // ZWÖLF
                  _PreviewZone(
                    id: 'zone_15',
                    left: 0.45,
                    top: 0.42,
                    width: 0.35,
                    height: 0.07,
                  ),
                  // ZW
                  _PreviewZone(
                    id: 'zone_16_zw',
                    left: 0.1,
                    top: 0.5,
                    width: 0.15,
                    height: 0.07,
                  ),
                  // EI
                  _PreviewZone(
                    id: 'zone_16_ei',
                    left: 0.25,
                    top: 0.5,
                    width: 0.15,
                    height: 0.07,
                  ),
                  // N
                  _PreviewZone(
                    id: 'zone_16_n',
                    left: 0.4,
                    top: 0.5,
                    width: 0.05,
                    height: 0.07,
                  ),
                  // EINS
                  _PreviewZone(
                    id: 'zone_16_s',
                    left: 0.45,
                    top: 0.5,
                    width: 0.09,
                    height: 0.07,
                  ),
                  // SIEBEN
                  _PreviewZone(
                    id: 'zone_17',
                    left: 0.52,
                    top: 0.5,
                    width: 0.40,
                    height: 0.07,
                  ),
                  // DREI
                  _PreviewZone(
                    id: 'zone_18',
                    left: 0.2,
                    top: 0.58,
                    width: 0.27,
                    height: 0.075,
                  ),
                  // FÜNF
                  _PreviewZone(
                    id: 'zone_19',
                    left: 0.6,
                    top: 0.58,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // ELF
                  _PreviewZone(
                    id: 'zone_20',
                    left: 0.1,
                    top: 0.66,
                    width: 0.22,
                    height: 0.07,
                  ),
                  // NEUN
                  _PreviewZone(
                    id: 'zone_21',
                    left: 0.32,
                    top: 0.66,
                    width: 0.28,
                    height: 0.07,
                  ),
                  // VIER
                  _PreviewZone(
                    id: 'zone_22',
                    left: 0.6,
                    top: 0.66,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // ZEHN
                  _PreviewZone(
                    id: 'zone_23',
                    left: 0.45,
                    top: 0.7,
                    width: 0.3,
                    height: 0.07,
                  ),
                  // SECHS
                  _PreviewZone(
                    id: 'zone_24',
                    left: 0.20,
                    top: 0.8,
                    width: 0.33,
                    height: 0.07,
                  ),
                  // UHR
                  _PreviewZone(
                    id: 'zone_25',
                    left: 0.66,
                    top: 0.8,
                    width: 0.25,
                    height: 0.07,
                  ),
                  // Benachrichtigung
                  _PreviewZone(
                    id: 'zone_26',
                    left: 0.2,
                    top: 0.9,
                    width: 0.2,
                    height: 0.07,
                  ),
                  // Alarm
                  _PreviewZone(
                    id: 'zone_27',
                    left: 0.4,
                    top: 0.9,
                    width: 0.15,
                    height: 0.07,
                  ),
                  // Timer
                  _PreviewZone(
                    id: 'zone_28',
                    left: 0.6,
                    top: 0.9,
                    width: 0.25,
                    height: 0.07,
                  ),
                  // ACHT
                  _PreviewZone(
                    id: 'zone_30',
                    left: 0.2,
                    top: 0.7,
                    width: 0.27,
                    height: 0.07,
                  ),

                  // Buchstaben, die nie beleuchtet werden:
                  // J
                  _PreviewZone(
                    id: 'zone_31',
                    left: 0.25,
                    top: 0.1,
                    width: 0.1,
                    height: 0.1,
                  ),
                  // L
                  _PreviewZone(
                    id: 'zone_32',
                    left: 0.55,
                    top: 0.1,
                    width: 0.04,
                    height: 0.1,
                  ),
                  // TF
                  _PreviewZone(
                    id: 'zone_33',
                    left: 0.1,
                    top: 0.35,
                    width: 0.14,
                    height: 0.07,
                  ),
                  // JM
                  _PreviewZone(
                    id: 'zone_34',
                    left: 0.75,
                    top: 0.35,
                    width: 0.14,
                    height: 0.07,
                  ),
                  // X
                  _PreviewZone(
                    id: 'zone_35',
                    left: 0.40,
                    top: 0.42,
                    width: 0.05,
                    height: 0.07,
                  ),
                  // T
                  _PreviewZone(
                    id: 'zone_36',
                    left: 0.8,
                    top: 0.42,
                    width: 0.05,
                    height: 0.07,
                  ),
                  // L
                  _PreviewZone(
                    id: 'zone_37',
                    left: 0.1,
                    top: 0.58,
                    width: 0.09,
                    height: 0.07,
                  ),
                  // CI
                  _PreviewZone(
                    id: 'zone_37_5',
                    left: 0.46,
                    top: 0.58,
                    width: 0.13,
                    height: 0.07,
                  ),
                  // U
                  _PreviewZone(
                    id: 'zone_38',
                    left: 0.1,
                    top: 0.7,
                    width: 0.08,
                    height: 0.07,
                  ),
                  // SI
                  _PreviewZone(
                    id: 'zone_39',
                    left: 0.73,
                    top: 0.7,
                    width: 0.15,
                    height: 0.07,
                  ),
                  // C
                  _PreviewZone(
                    id: 'zone_40',
                    left: 0.1,
                    top: 0.8,
                    width: 0.09,
                    height: 0.07,
                  ),
                  // TL
                  _PreviewZone(
                    id: 'zone_41',
                    left: 0.53,
                    top: 0.8,
                    width: 0.14,
                    height: 0.07,
                  ),
                ];

                Color _zoneColor(
                  _PreviewZone zone,
                  Color baseColor,
                  int minuteMod5,
                ) {
                  // Wenn die Uhr aus ist, alles transparent
                  if (((powerOn == 0) || _inactivityUiOverlay) &&
                      !_espDiscoveryInProgress) {
                    return Colors.transparent;
                  }
                  Set<String> getActiveZones(int hour, int minute) {
                    final zones = <String>{};

                    // ES IST immer an
                    zones.addAll(['zone_5', 'zone_6']);

                    int m5 = (minute / 5).floor();
                    int displayHour = hour;

                    switch (m5) {
                      case 0:
                        zones.add('zone_25'); // UHR
                        break;

                      case 1:
                        zones.addAll(['zone_7', 'zone_12']); // FÜNF NACH
                        break;

                      case 2:
                        zones.addAll(['zone_8', 'zone_12']); // ZEHN NACH
                        break;

                      case 3:
                        zones.addAll(['zone_11', 'zone_12']); // VIERTEL NACH
                        break;

                      case 4:
                        zones.addAll(['zone_9', 'zone_12']); // ZWANZIG NACH
                        break;

                      case 5:
                        zones.addAll([
                          'zone_7',
                          'zone_13',
                          'zone_14',
                        ]); // FÜNF VOR HALB
                        displayHour++;
                        break;

                      case 6:
                        zones.add('zone_14'); // HALB
                        displayHour++;
                        break;

                      case 7:
                        zones.addAll([
                          'zone_7',
                          'zone_12',
                          'zone_14',
                        ]); // FÜNF NACH HALB
                        displayHour++;
                        break;

                      case 8:
                        zones.addAll(['zone_9', 'zone_13']); // ZWANZIG VOR
                        displayHour++;
                        break;

                      case 9:
                        zones.addAll(['zone_11', 'zone_13']); // DREIVIERTEL
                        displayHour++;
                        break;

                      case 10:
                        zones.addAll(['zone_8', 'zone_13']); // ZEHN VOR
                        displayHour++;
                        break;

                      case 11:
                        zones.addAll(['zone_7', 'zone_13']); // FÜNF VOR
                        displayHour++;
                        break;
                    }

                    // Stunde normalisieren (1–12)
                    displayHour = ((displayHour - 1) % 12) + 1;

                    switch (displayHour) {
                      case 1:
                        zones.add('zone_16_ei');
                        zones.add('zone_16_n');

                        // Nicht bei voller Stunde -> EINS
                        if (m5 != 0) {
                          zones.add('zone_16_s');
                        }
                        break;
                      case 2:
                        zones.add('zone_16_zw'); // ZWEI (ZW)
                        zones.add('zone_16_ei'); // ZWEI (EI)
                        break;
                      case 3:
                        zones.add('zone_18');
                        break;
                      case 4:
                        zones.add('zone_22');
                        break;
                      case 5:
                        zones.add('zone_19');
                        break;
                      case 6:
                        zones.add('zone_24');
                        break;
                      case 7:
                        zones.add('zone_16_s');
                        zones.add('zone_17');
                        break;
                      case 8:
                        zones.add('zone_30'); // ✅ ACHT
                        break;
                      case 9:
                        zones.add('zone_21');
                        break;
                      case 10:
                        zones.add('zone_23');
                        break;
                      case 11:
                        zones.add('zone_20');
                        break;
                      case 12:
                        zones.add('zone_15');
                        break;
                    }

                    return zones;
                  }

                  final activeZones = getActiveZones(
                    autoAktstunde,
                    autoAktminute,
                  );

                  const inactiveColor = Color.fromARGB(
                    110,
                    110,
                    110,
                    110,
                  ); //Color.fromARGB(128, 120, 120, 120);

                  // Immer aus LEDS
                  const alwaysInactiveZones = {
                    'zone_31',
                    'zone_32',
                    'zone_33',
                    'zone_34',
                    'zone_35',
                    'zone_36',
                    'zone_37',
                    'zone_37_5',
                    'zone_38',
                    'zone_39',
                    'zone_40',
                    'zone_41',
                  };

                  if (alwaysInactiveZones.contains(zone.id)) {
                    return inactiveColor;
                  }

                  // Minutenpunkte (Ecken) – kumulativ wie ESP
                  if (zone.id == 'zone_1')
                    return minuteMod5 >= 1 ? baseColor : inactiveColor;
                  if (zone.id == 'zone_2')
                    return minuteMod5 >= 2 ? baseColor : inactiveColor;
                  if (zone.id == 'zone_4')
                    return minuteMod5 >= 3 ? baseColor : inactiveColor;
                  if (zone.id == 'zone_3')
                    return minuteMod5 >= 4 ? baseColor : inactiveColor;

                  // Notification (LED 114)
                  if (zone.id == 'zone_26') {
                    return newNotification == 1 ? baseColor : inactiveColor;
                  }

                  // Alarm (LED 115)
                  if (zone.id == 'zone_27') {
                    return alarmFinished ? baseColor : inactiveColor;
                  }

                  // Timer (LED 116)
                  if (zone.id == 'zone_28') {
                    return timerFinished ? baseColor : inactiveColor;
                  }

                  // Wordclock
                  // Wordclock
                  bool isActive = activeZones.contains(zone.id);

                  // 🔥 HIER kommt die Helligkeit rein
                  if (isActive) {
                    if (brightness == 0) {
                      return inactiveColor; // auch aktive werden grau
                    }
                    return baseColor;
                  }

                  // 👉 HIER war vorher black → jetzt grau
                  return inactiveColor;
                }

                Widget _buildZone(_PreviewZone zone, Color color) {
                  return Positioned.fromRect(
                    rect: zone.toRect(side),
                    child: Container(color: color),
                  );
                }

                // Helper that builds the Stack (bg rect + image) using the
                // provided background color. Defined inside so `side` is in
                // scope.
                Widget buildStack(Color bgColor, int minuteMod5) {
                  return RepaintBoundary(
                    child: Center(
                      child: ClipRRect(
                        borderRadius: BorderRadius.circular(12),
                        child: SizedBox(
                          width: side,
                          height: side,
                          child: Stack(
                            alignment: Alignment.center,
                            children: [
                              // Neutral base so the preview sits on a stable background.
                              Container(
                                width: side,
                                height: side,
                                color: Colors.black,
                              ),
                              ...previewZones.map(
                                (zone) => _buildZone(
                                  zone,
                                  _zoneColor(zone, bgColor, minuteMod5),
                                ),
                              ),
                              // preview image on top — request decoded size to match
                              // the box to reduce decode overhead.
                              Builder(
                                builder: (ctx) {
                                  final dpr =
                                      MediaQuery.of(ctx).devicePixelRatio;
                                  final int cache = (side * dpr).round();
                                  return Image.asset(
                                    'assets/images/wordclock_preview_new_2.png',
                                    fit: BoxFit.contain,
                                    cacheWidth: cache,
                                    cacheHeight: cache,
                                    gaplessPlayback: true,
                                    frameBuilder: (
                                      context,
                                      child,
                                      frame,
                                      wasSynchronouslyLoaded,
                                    ) {
                                      // When the first non-null frame arrives mark the
                                      // preview as painted so the scaffold can switch
                                      // to its normal background color immediately.
                                      if (frame != null && !_previewPainted) {
                                        WidgetsBinding.instance
                                            .addPostFrameCallback((_) {
                                              if (!mounted) return;
                                              setState(() {
                                                _previewPainted = true;
                                              });
                                            });
                                      }
                                      return child;
                                    },
                                  );
                                },
                              ),
                            ],
                          ),
                        ),
                      ),
                    ),
                  );
                }

                // When the clock is powered off (or we're showing the
                // inactivity overlay) we want the box behind the preview
                // image to be pure black regardless of the selected color.
                // Otherwise keep the existing behavior (use the
                // colorNotifier if present or the canonical RGB fallback).
                final bool uiOff =
                    ((powerOn == 0) || _inactivityUiOverlay) &&
                    !_espDiscoveryInProgress;
                if (uiOff) {
                  // Im AUS-Zustand: alles schwarz, kein Bild
                  return RepaintBoundary(
                    child: Center(
                      child: ClipRRect(
                        borderRadius: BorderRadius.circular(12),
                        child: SizedBox(
                          width: side,
                          height: side,
                          child: Container(
                            width: side,
                            height: side,
                            color: Colors.black,
                          ),
                        ),
                      ),
                    ),
                  );
                }

                // If we have a color notifier use it so the background updates
                // immediately when the user selects a new swatch in the
                // VisualisationCard. Otherwise fall back to canonical RGB ints.
                if (colorNotifier != null && brightnessNotifier != null) {
                  return ValueListenableBuilder<double>(
                    valueListenable: brightnessNotifier!,
                    builder: (context, brightnessValue, _) {
                      return ValueListenableBuilder<Color>(
                        valueListenable: colorNotifier!,
                        builder: (context, value, child) {
                          final base = Color.fromARGB(
                            255,
                            value.red.clamp(0, 255),
                            value.green.clamp(0, 255),
                            value.blue.clamp(0, 255),
                          );
                          return ValueListenableBuilder<int>(
                            valueListenable: _autoAktHourNotifier,
                            builder: (context, hour, __) {
                              return ValueListenableBuilder<int>(
                                valueListenable: _autoAktMinuteNotifier,
                                builder: (context, minute, ___) {
                                  return ValueListenableBuilder<int>(
                                    valueListenable: _autoAktMinuteMod5Notifier,
                                    builder: (context, minuteMod5, ____) {
                                      return buildStack(
                                        _applyPreviewBrightness(
                                          base,
                                          brightnessValue,
                                        ),
                                        minuteMod5,
                                      );
                                    },
                                  );
                                },
                              );
                            },
                          );
                        },
                      );
                    },
                  );
                }

                if (colorNotifier != null) {
                  return ValueListenableBuilder<Color>(
                    valueListenable: colorNotifier!,
                    builder: (context, value, child) {
                      final base = Color.fromARGB(
                        255,
                        value.red.clamp(0, 255),
                        value.green.clamp(0, 255),
                        value.blue.clamp(0, 255),
                      );
                      return ValueListenableBuilder<int>(
                        valueListenable: _autoAktHourNotifier,
                        builder: (context, hour, __) {
                          return ValueListenableBuilder<int>(
                            valueListenable: _autoAktMinuteNotifier,
                            builder: (context, minute, ___) {
                              return ValueListenableBuilder<int>(
                                valueListenable: _autoAktMinuteMod5Notifier,
                                builder: (context, minuteMod5, ____) {
                                  return buildStack(
                                    _applyPreviewBrightness(base, brightness),
                                    minuteMod5,
                                  );
                                },
                              );
                            },
                          );
                        },
                      );
                    },
                  );
                }

                final fallback = Color.fromARGB(
                  255,
                  selectedColorRed.clamp(0, 255),
                  selectedColorGreen.clamp(0, 255),
                  selectedColorBlue.clamp(0, 255),
                );
                return ValueListenableBuilder<int>(
                  valueListenable: _autoAktHourNotifier,
                  builder: (context, hour, __) {
                    return ValueListenableBuilder<int>(
                      valueListenable: _autoAktMinuteNotifier,
                      builder: (context, minute, ___) {
                        return ValueListenableBuilder<int>(
                          valueListenable: _autoAktMinuteMod5Notifier,
                          builder: (context, minuteMod5, ____) {
                            return buildStack(
                              _applyPreviewBrightness(fallback, brightness),
                              minuteMod5,
                            );
                          },
                        );
                      },
                    );
                  },
                );
              }

              // linke Spalte: optional cardWidth übergeben (bei wide layout)
              Widget leftColumn({double? cardWidth}) {
                final bool uiOff =
                    ((powerOn == 0) || _inactivityUiOverlay) &&
                    !_espDiscoveryInProgress;
                final bool _cardsDisabled = uiOff;
                return SingleChildScrollView(
                  padding: const EdgeInsets.only(top: 10, bottom: 24),
                  child: Padding(
                    // only add horizontal padding for the narrow layout
                    padding: EdgeInsets.symmetric(
                      horizontal:
                          cardWidth == null ? columnHorizontalPadding : 0,
                    ),
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.stretch,
                      children: [
                        // Bild immer voll sichtbar, unabhängig von powerOn/Opacity
                        if (!sideBySide)
                          LayoutBuilder(
                            builder: (ctx, c) {
                              final double side = c.maxWidth;
                              return imageBox(side);
                            },
                          ),
                        if (!sideBySide) const SizedBox(height: 12),
                        const SizedBox(height: 8),
                        // Ab hier Karten ggf. deaktiviert/transparent
                        AbsorbPointer(
                          absorbing: _cardsDisabled,
                          child: Opacity(
                            opacity: _cardsDisabled ? 0.45 : 1.0,
                            child: Column(
                              crossAxisAlignment: CrossAxisAlignment.stretch,
                              children: [
                                // Beim Vorhandensein von cardWidth: Cards zentrieren und auf diese Breite beschränken
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: card_connections(),
                                    ),
                                  ),
                                if (cardWidth == null) card_connections(),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: visual.VisualisationCard(
                                        brightness: brightness,
                                        brightnessNotifier: brightnessNotifier,
                                        onBrightnessChanged:
                                            (b) => setState(() {
                                              brightness = b;
                                            }),
                                        colorNotifier: colorNotifier,
                                        color: Color.fromARGB(
                                          255,
                                          selectedColorRed,
                                          selectedColorGreen,
                                          selectedColorBlue,
                                        ),
                                        onColorChanged:
                                            (c) => setState(() {
                                              selectedColorRed = c.red;
                                              selectedColorGreen = c.green;
                                              selectedColorBlue = c.blue;
                                            }),
                                      ),
                                    ),
                                  ),
                                if (cardWidth == null)
                                  visual.VisualisationCard(
                                    brightness: brightness,
                                    brightnessNotifier: brightnessNotifier,
                                    onBrightnessChanged:
                                        (b) => setState(() {
                                          brightness = b;
                                        }),
                                    colorNotifier: colorNotifier,
                                    color: Color.fromARGB(
                                      255,
                                      selectedColorRed,
                                      selectedColorGreen,
                                      selectedColorBlue,
                                    ),
                                    onColorChanged:
                                        (c) => setState(() {
                                          selectedColorRed = c.red;
                                          selectedColorGreen = c.green;
                                          selectedColorBlue = c.blue;
                                        }),
                                  ),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: _safeCard(
                                        () => automation.AutomationCard(
                                          enableNightMode: enableNightMode,
                                          onHour: displayOnStunden,
                                          onMinute: displayOnMinuten,
                                          offHour: displayOffStunden,
                                          offMinute: displayOffMinuten,
                                          onEnableChanged: (v) {
                                            setState(() {
                                              enableNightMode = v;
                                            });
                                            _updateNewChanges();
                                          },
                                          onOnTimeChanged: (totalMinutes) {
                                            setState(() {
                                              displayOnStunden =
                                                  totalMinutes ~/ 60;
                                              displayOnMinuten =
                                                  totalMinutes % 60;
                                            });
                                            _updateNewChanges();
                                          },
                                          onOffTimeChanged: (totalMinutes) {
                                            setState(() {
                                              displayOffStunden =
                                                  totalMinutes ~/ 60;
                                              displayOffMinuten =
                                                  totalMinutes % 60;
                                            });
                                            _updateNewChanges();
                                          },
                                        ),
                                        label: 'Automation',
                                      ),
                                    ),
                                  ),
                                if (cardWidth == null)
                                  _safeCard(
                                    () => automation.AutomationCard(
                                      enableNightMode: enableNightMode,
                                      onHour: displayOnStunden,
                                      onMinute: displayOnMinuten,
                                      offHour: displayOffStunden,
                                      offMinute: displayOffMinuten,
                                      onEnableChanged: (v) {
                                        setState(() {
                                          enableNightMode = v;
                                        });
                                        _updateNewChanges();
                                      },
                                      onOnTimeChanged: (totalMinutes) {
                                        setState(() {
                                          displayOnStunden = totalMinutes ~/ 60;
                                          displayOnMinuten = totalMinutes % 60;
                                        });
                                        _updateNewChanges();
                                      },
                                      onOffTimeChanged: (totalMinutes) {
                                        setState(() {
                                          displayOffStunden =
                                              totalMinutes ~/ 60;
                                          displayOffMinuten = totalMinutes % 60;
                                        });
                                        _updateNewChanges();
                                      },
                                    ),
                                    label: 'Automation',
                                  ),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: card_alarm(),
                                    ),
                                  ),
                                if (cardWidth == null) card_alarm(),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: card_timer(),
                                    ),
                                  ),
                                if (cardWidth == null) card_timer(),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: offline.OfflineModeCard(
                                        offlineMode: offlineMode,
                                        utcSecond: aktsekunde,
                                        utcMinute: aktminute,
                                        utcHour: aktstunde,
                                        isConnected: isConnected,
                                        onOfflineModeChanged:
                                            (v) => setState(() {
                                              offlineMode = v;
                                              debugPrint(
                                                'offlineMode=$offlineMode',
                                              );
                                              _updateNewChanges();
                                              // If offline mode is enabled, clear Wi‑Fi credentials
                                              if (offlineMode == 1) {
                                                ssid = '';
                                                password = '';
                                                _ssidController.clear();
                                                _passwordController.clear();
                                                debugPrint(
                                                  'offlineMode enabled -> cleared ssid/password',
                                                );
                                              }
                                            }),
                                        onSetUtcTime: (h, m, s) {
                                          setState(() {
                                            aktstunde = h;
                                            aktminute = m;
                                            aktsekunde = s;
                                            debugPrint(
                                              'offline time set: $h:$m:$s',
                                            );
                                          });
                                          _restartAutoAktClockFromBase();
                                          sendParametersToESP(
                                            onSuccess: () {
                                              setState(() {
                                                _baseAktstunde = aktstunde;
                                                _baseAktminute = aktminute;
                                                _baseAktsekunde = aktsekunde;
                                                // Offline-Änderungen gelten als bestätigt, wenn Zeit jetzt gesendet wurde
                                                _baseOfflineMode = offlineMode;
                                                // Auch Verbindungs-Baselines aktualisieren
                                                _baseSsid = ssid;
                                                _basePassword = password;
                                                newChanges =
                                                    _computeNewChanges();
                                              });
                                            },
                                          );
                                        },
                                      ),
                                    ),
                                  ),
                                if (cardWidth == null)
                                  offline.OfflineModeCard(
                                    offlineMode: offlineMode,
                                    utcSecond: aktsekunde,
                                    utcMinute: aktminute,
                                    utcHour: aktstunde,
                                    isConnected: isConnected,
                                    onOfflineModeChanged:
                                        (v) => setState(() {
                                          offlineMode = v;
                                          debugPrint(
                                            'offlineMode=$offlineMode',
                                          );
                                          _updateNewChanges();
                                          // If offline mode is enabled, clear Wi‑Fi credentials
                                          if (offlineMode == 1) {
                                            ssid = '';
                                            password = '';
                                            _ssidController.clear();
                                            _passwordController.clear();
                                            debugPrint(
                                              'offlineMode enabled -> cleared ssid/password',
                                            );
                                          }
                                        }),
                                    onSetUtcTime: (h, m, s) {
                                      setState(() {
                                        aktstunde = h;
                                        aktminute = m;
                                        aktsekunde = s;
                                        debugPrint(
                                          'offline time set: $h:$m:$s',
                                        );
                                      });
                                      _restartAutoAktClockFromBase();
                                      sendParametersToESP(
                                        onSuccess: () {
                                          setState(() {
                                            _baseAktstunde = aktstunde;
                                            _baseAktminute = aktminute;
                                            _baseAktsekunde = aktsekunde;
                                            // Offline-Änderungen gelten als bestätigt, wenn Zeit jetzt gesendet wurde
                                            _baseOfflineMode = offlineMode;
                                            // Auch Verbindungs-Baselines aktualisieren
                                            _baseSsid = ssid;
                                            _basePassword = password;
                                            newChanges = _computeNewChanges();
                                          });
                                        },
                                      );
                                    },
                                  ),
                                const SizedBox(height: 12),
                                if (cardWidth != null)
                                  Center(
                                    child: SizedBox(
                                      width: cardWidth,
                                      child: notif.NotificationCard(
                                        notificationEnable: notificationEnable,
                                        onNotificationChanged:
                                            (v) => setState(() {
                                              notificationEnable = v;
                                              if (notificationEnable == 0) {
                                                newNotification = 0;
                                              }
                                              debugPrint(
                                                'Notification changed -> notificationEnable=$notificationEnable',
                                              );
                                              // nur Apply-Flow, kein sofortiges Senden
                                              newChanges = _computeNewChanges();
                                            }),
                                      ),
                                    ),
                                  ),
                                if (cardWidth == null)
                                  notif.NotificationCard(
                                    notificationEnable: notificationEnable,
                                    onNotificationChanged:
                                        (v) => setState(() {
                                          notificationEnable = v;
                                          if (notificationEnable == 0) {
                                            newNotification = 0;
                                          }
                                          debugPrint(
                                            'Notification changed -> notificationEnable=$notificationEnable',
                                          );
                                          // nur Apply-Flow, kein sofortiges Senden
                                          newChanges = _computeNewChanges();
                                        }),
                                  ),
                                const SizedBox(height: 12),
                              ],
                            ),
                          ),
                        ),
                        if (isPortrait)
                          Text(
                            'Version 1.0.0',
                            textAlign: TextAlign.center,
                            style: TextStyle(
                              fontSize: 11,
                              color: Colors.grey.shade500,
                              letterSpacing: 0.2,
                            ),
                          ),
                      ],
                    ),
                  ),
                );
              }

              if (!sideBySide) {
                // Hochkant oder zu schmal im Querformat: Bild über den Cards
                return leftColumn();
              } else {
                // Querformat: Bild links neben den Cards
                // compute per-column available width. Each column will
                // contain: [gutter | content | gutter] so that the distance from the
                // content edges to both the window edges and the divider equals
                // `columnHorizontalPadding`.
                final double columnAvailable =
                    (constraints.maxWidth - verticalDividerWidth) / 2;

                // content width inside a column after reserving left/right gutter
                final double contentWidth = (columnAvailable -
                        (2 * columnHorizontalPadding))
                    .clamp(0.0, double.infinity);

                final double side = contentWidth.clamp(
                  imageMinSide,
                  imageMaxSide,
                );

                return Row(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    // linker Bereich: feste Breite = columnAvailable
                    SizedBox(
                      width: columnAvailable,
                      child: SizedBox(
                        height: constraints.maxHeight,
                        child: Center(
                          child: Padding(
                            padding: const EdgeInsets.symmetric(
                              horizontal: columnHorizontalPadding,
                            ),
                            child: imageBox(side),
                          ),
                        ),
                      ),
                    ),

                    // vertikaler Trenner mit symmetrischem Abstand
                    const VerticalDivider(
                      width: verticalDividerWidth,
                      thickness: 1,
                      indent: 12,
                      endIndent: 12,
                      color: Color(0xFFE9EEF3),
                    ),

                    // rechter Bereich: feste Breite = columnAvailable -> Cards mit contentWidth
                    SizedBox(
                      width: columnAvailable,
                      child: Padding(
                        padding: const EdgeInsets.symmetric(
                          horizontal: columnHorizontalPadding,
                        ),
                        child: leftColumn(cardWidth: side),
                      ),
                    ),
                  ],
                );
              }
            },
          ),
        ),
      ),
      bottomNavigationBar:
          isPortraitScreen
              ? null
              : SafeArea(
                top: false,
                child: Padding(
                  padding: const EdgeInsets.only(bottom: 8),
                  child: Text(
                    'Version 1.0.0',
                    textAlign: TextAlign.center,
                    style: TextStyle(
                      fontSize: 11,
                      color: Colors.grey.shade500,
                      letterSpacing: 0.2,
                    ),
                  ),
                ),
              ),
    );
  }

  // Build the connections card using this state's canonical fields so the
  // callbacks can directly update `Ssid`, `Password` and `LoginSaved`.
  Widget card_connections() {
    return conn.EspWifiCard(
      loginSaved: loginsaved,
      ssid: ssid,
      password: password,
      ssidController: _ssidController,
      passwordController: _passwordController,
      onConnect: (newSsid, newPassword) async {
        // Update state and send via standard send mechanism with restart
        setState(() {
          ssid = newSsid;
          password = newPassword;
          _ssidController.text = newSsid;
          _passwordController.text = newPassword;
          if (newSsid.isNotEmpty && newSsid.toLowerCase() != 'esp') {
            offlineMode = 0;
          }
          newChanges = false; // Clear changes flag since we're sending
        });

        // Use standard send mechanism with forced restart
        sendParametersToESP(
          onSuccess: () {
            setState(() {
              loginsaved = 1;
              isConnected = 1;
              _baseSsid = ssid;
              _basePassword = password;
              _baseBrightness = brightness;
              _baseSelectedColorRed = selectedColorRed;
              _baseSelectedColorGreen = selectedColorGreen;
              _baseSelectedColorBlue = selectedColorBlue;
              _baseEnableNightMode = enableNightMode;
              _baseDisplayOffStunden = displayOffStunden;
              _baseDisplayOffMinuten = displayOffMinuten;
              _baseDisplayOnStunden = displayOnStunden;
              _baseDisplayOnMinuten = displayOnMinuten;
              _baseAlarmEnable = alarmEnable;
              _baseAlarmTimeStunden = alarmTimeStunden;
              _baseAlarmTimeMinuten = alarmTimeMinuten;
              _baseTimerEnable = timerEnable;
              _baseTimerAusloesungStunden = timerAusloesungStunden;
              _baseTimerAusloesungMinuten = timerAusloesungMinuten;
              _baseTimerAusloesungSekunden = timerAusloesungSekunden;
              _baseTimerDurationStunden = timerDurationStunden;
              _baseTimerDurationMinuten = timerDurationMinuten;
              _baseTimerDurationSekunden = timerDurationSekunden;
              _baseOfflineMode = offlineMode;
              _baseNotificationEnable = notificationEnable;
              newChanges = _computeNewChanges();
            });
          },
          forceRestart: true, // Always restart after connect
        );
      },
      onDisconnect: () async {
        // Clear canonical fields and controllers on disconnect
        setState(() {
          loginsaved = 0;
          ssid = '';
          password = '';
          _ssidController.clear();
          _passwordController.clear();
          newChanges = false; // Clear changes flag since we're sending
        });

        // Send disconnect via standard mechanism with forced restart
        sendParametersToESP(
          onSuccess: () {
            setState(() {
              isConnected = 0;
              _baseSsid = '';
              _basePassword = '';
              _baseBrightness = brightness;
              _baseSelectedColorRed = selectedColorRed;
              _baseSelectedColorGreen = selectedColorGreen;
              _baseSelectedColorBlue = selectedColorBlue;
              _baseEnableNightMode = enableNightMode;
              _baseDisplayOffStunden = displayOffStunden;
              _baseDisplayOffMinuten = displayOffMinuten;
              _baseDisplayOnStunden = displayOnStunden;
              _baseDisplayOnMinuten = displayOnMinuten;
              _baseAlarmEnable = alarmEnable;
              _baseAlarmTimeStunden = alarmTimeStunden;
              _baseAlarmTimeMinuten = alarmTimeMinuten;
              _baseTimerEnable = timerEnable;
              _baseTimerAusloesungStunden = timerAusloesungStunden;
              _baseTimerAusloesungMinuten = timerAusloesungMinuten;
              _baseTimerAusloesungSekunden = timerAusloesungSekunden;
              _baseTimerDurationStunden = timerDurationStunden;
              _baseTimerDurationMinuten = timerDurationMinuten;
              _baseTimerDurationSekunden = timerDurationSekunden;
              _baseOfflineMode = offlineMode;
              _baseNotificationEnable = notificationEnable;
              newChanges = _computeNewChanges();
            });
          },
          forceRestart: true, // Always restart after disconnect
        );
      },
    );
  }

  // Build the timer card using this state's canonical timer fields so the
  // TimerCard can update the state via callbacks.
  Widget card_timer() {
    // Timer-Initialisierung: Berechne verbleibende Zeit nur, wenn mindestens eine Auslösezeit ≠ 0 ist
    int initialHours = timerDurationStunden;
    int initialMinutes = timerDurationMinuten;
    int initialSeconds = timerDurationSekunden;
    if (timerEnable == 1 &&
        (timerAusloesungStunden != 0 ||
            timerAusloesungMinuten != 0 ||
            timerAusloesungSekunden != 0)) {
      final now = DateTime.now();
      int startSeconds =
          timerAusloesungStunden * 3600 +
          timerAusloesungMinuten * 60 +
          timerAusloesungSekunden;
      int durationSeconds =
          timerDurationStunden * 3600 +
          timerDurationMinuten * 60 +
          timerDurationSekunden;
      int ausloeseSeconds = (startSeconds + durationSeconds) % (24 * 3600);
      int nowSeconds = now.hour * 3600 + now.minute * 60 + now.second;
      // Prüfe, ob Timer abgelaufen ist (jetzt >= Auslösezeit + Dauer, inkl. Mitternacht-Überlauf)
      bool expired = false;
      if (startSeconds <= ausloeseSeconds) {
        // Normaler Fall, kein Mitternacht-Überlauf
        expired =
            (nowSeconds >= ausloeseSeconds) || (nowSeconds < startSeconds);
      } else {
        // Mitternacht-Überlauf: Auslösung ist am nächsten Tag
        expired =
            (nowSeconds >= ausloeseSeconds) && (nowSeconds < startSeconds);
      }
      if (expired) {
        initialHours = 0;
        initialMinutes = 0;
        initialSeconds = 0;
      } else {
        int remaining = (ausloeseSeconds - nowSeconds);
        if (remaining < 0) remaining += 24 * 3600;
        initialHours = remaining ~/ 3600;
        initialMinutes = (remaining % 3600) ~/ 60;
        initialSeconds = remaining % 60;
      }
    }
    return timer.TimerCard(
      initialHours: initialHours,
      initialMinutes: initialMinutes,
      initialSeconds: initialSeconds,
      timerEnable: timerEnable,
      onTimerEnableChanged:
          (val) => setState(() {
            _expectingInitialTimerDuration = val == 1;
            timerEnable = val;
            if (val == 0) {
              timerDurationStunden = 0;
              timerDurationMinuten = 0;
              timerDurationSekunden = 0;
              timerAusloesungStunden = 0;
              timerAusloesungMinuten = 0;
              timerAusloesungSekunden = 0;
              _expectingInitialTimerDuration = false;
              sendParametersToESP();
            } else {
              sendParametersToESP();
            }
          }),
      onTimerDurationChanged:
          (seconds) => setState(() {
            if (!_expectingInitialTimerDuration) return;
            _expectingInitialTimerDuration = false;
            final s = seconds.clamp(0, 24 * 3600);
            timerDurationStunden = s ~/ 3600;
            timerDurationMinuten = (s % 3600) ~/ 60;
            timerDurationSekunden = s % 60;
            // Speichere Systemzeit als Auslösezeit
            final now = DateTime.now();
            timerAusloesungStunden = now.hour;
            timerAusloesungMinuten = now.minute;
            timerAusloesungSekunden = now.second;
            sendParametersToESP();
          }),
      onTimerFinished: _onTimerFinished,
    );
  }

  // Build the alarm card using this state's canonical alarm fields so the
  // AlarmCard can update the state via callbacks.
  Widget card_alarm() {
    return alarm.AlarmCard(
      alarmEnable: alarmEnable,
      onAlarmEnableChanged:
          (val) => setState(() {
            alarmEnable = val;
            if (val == 0) {
              // When alarm is deactivated externally, clear stored time fields
              alarmTimeStunden = 0;
              alarmTimeMinuten = 0;
            }
            debugPrint('Alarm enable changed -> alarmEnable=$alarmEnable');
            sendParametersToESP();
          }),
      onAlarmTimeChanged:
          (totalMinutes) => setState(() {
            final safe = totalMinutes.clamp(0, 24 * 60 - 1);
            alarmTimeStunden = safe ~/ 60;
            alarmTimeMinuten = safe % 60;
            debugPrint(
              'Alarm time set -> ${alarmTimeStunden}:${alarmTimeMinuten}',
            );
            sendParametersToESP();
          }),
      onAlarmFinished: _onAlarmFinished,
    );
  }
}

class _PreviewZone {
  final String id;
  final double left;
  final double top;
  final double width;
  final double height;

  const _PreviewZone({
    required this.id,
    required this.left,
    required this.top,
    required this.width,
    required this.height,
  });

  Rect toRect(double side) {
    return Rect.fromLTWH(left * side, top * side, width * side, height * side);
  }
}

// --- Cards: keine horizontalen Margins mehr, Spalten-Padding sorgt für Abstand ---

Widget cardBase(String title) {
  return Card(
    color: Colors.white,
    elevation: 1,
    shape: RoundedRectangleBorder(
      side: BorderSide(color: Colors.grey.shade200, width: 1),
      borderRadius: BorderRadius.circular(14),
    ),
    child: SizedBox(
      height: 140,
      child: Padding(
        padding: const EdgeInsets.all(14),
        child: Center(
          child: Text(
            title,
            style: const TextStyle(
              fontSize: 16,
              fontWeight: FontWeight.w600,
              color: Colors.black87,
            ),
          ),
        ),
      ),
    ),
  );
}

/// Einheitlicher Dialog-Wrapper für alle Dialoge (maxWidth, responsive)
class ResponsiveDialog extends StatelessWidget {
  final Widget child;
  final double maxWidth;
  const ResponsiveDialog({super.key, required this.child, this.maxWidth = 400});
  @override
  Widget build(BuildContext context) {
    final double screenWidth = MediaQuery.of(context).size.width;
    final double dialogWidth =
        screenWidth < maxWidth + 32 ? screenWidth - 32 : maxWidth;
    return Center(
      child: ConstrainedBox(
        constraints: BoxConstraints(maxWidth: dialogWidth),
        child: child,
      ),
    );
  }
}
