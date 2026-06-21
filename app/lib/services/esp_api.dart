import 'dart:async';
import 'dart:convert';
import 'package:http/http.dart' as http;
import 'package:flutter/foundation.dart';

/// API-Client für die Kommunikation mit der WordClock-ESP-Firmware.
/// Kapselt Discovery, Parameter-Download und -Upload.
class EspApi {
  /// Letzte erfolgreiche Basis-URL (STA-Modus), um Discovery zu beschleunigen.
  static Uri? _cachedBase;

  /// Discovery-Kandidaten (Reihenfolge: AP-IP, mDNS, Fallback-IP).
  /// Wird für die automatische Suche nach der WordClock verwendet.
  static final List<Uri> _candidates = <Uri>[
    Uri.parse('http://192.168.10.2'),
    Uri.parse('http://wordclock.local'),
    Uri.parse('http://www.wordclock.local'),
  ];

  /// Sucht die Basis-URL des ESP (WordClock).
  ///
  /// 1. Versucht zuerst die gecachte URL (schnell).
  /// 2. Probiert alle Kandidaten parallel mit steigendem Timeout (für mDNS).
  /// Gibt zurück, sobald ein Kandidat erfolgreich antwortet.
  static Future<Uri?> findBase({
    Duration cacheTimeout = const Duration(milliseconds: 800),
    Duration discoveryTimeout = const Duration(seconds: 5),
  }) async {
    // 1) Versuche zuerst die gecachte Basis-URL (falls vorhanden)
    if (_cachedBase != null) {
      final cached = _cachedBase!;
      try {
        debugPrint('[ESP API] Trying cached: $cached');
        final res = await http
            .get(cached.replace(path: '/api/ping'))
            .timeout(cacheTimeout);
        debugPrint(
          '[ESP API] Response from cached ${cached.host}: ${res.statusCode}',
        );
        if (res.statusCode == 200) {
          debugPrint('[ESP API] ✓ Cached base still valid');
          return cached;
        }
      } catch (e) {
        debugPrint('[ESP API] ✗ Cached base failed: $e');
        _cachedBase = null; // Clear invalid cache
      }
    }

    // 2) Probiere alle Kandidaten in mehreren Runden mit steigendem Timeout.
    // Gibt sofort zurück, wenn einer erfolgreich ist.
    Uri? found;
    Future<Uri?> roundProbe(
      Duration perRequestTimeout,
      Duration roundBudget,
    ) async {
      debugPrint(
        '[ESP API] Parallel discovery (per-request: ${perRequestTimeout.inSeconds}s, round budget: ${roundBudget.inSeconds}s)',
      );
      final completer = Completer<Uri?>();

      for (final base in _candidates) {
        () async {
          try {
            debugPrint('[ESP API] Trying: $base');
            final uri = base.replace(path: '/api/ping');
            final res = await http.get(uri).timeout(perRequestTimeout);
            debugPrint('[ESP API] Response from $base: ${res.statusCode}');
            if (res.statusCode == 200) {
              if (!completer.isCompleted) {
                debugPrint('[ESP API] ✓ Connected to: $base');
                completer.complete(base);
              }
            }
          } catch (e) {
            debugPrint('[ESP API] ✗ Failed to reach $base: $e');
          }
        }();
      }

      // Wait for first success or the round budget timeout
      return Future.any(<Future<Uri?>>[
        completer.future,
        Future<Uri?>.delayed(roundBudget, () => null),
      ]).catchError((_) => null);
    }

    // Mehrstufige Discovery: Runde 1 = discoveryTimeout, dann x2, dann x3
    final d1 = discoveryTimeout;
    final d2 = Duration(milliseconds: discoveryTimeout.inMilliseconds * 2);
    final d3 = Duration(milliseconds: discoveryTimeout.inMilliseconds * 3);
    final roundBudgets = <Duration>[
      d1 + const Duration(seconds: 1),
      d2 + const Duration(seconds: 1),
      d3 + const Duration(seconds: 1),
    ];
    final perRequest = <Duration>[d1, d2, d3];

    for (var i = 0; i < roundBudgets.length; i++) {
      found = await roundProbe(perRequest[i], roundBudgets[i]);
      if (found != null) {
        _cachedBase = found; // Cache for next time
        return found;
      }
    }

    debugPrint('[ESP API] ✗ No ESP found after all discovery rounds');
    return null;
  }

  /// Lädt die aktuellen Parameter vom ESP (GET /api/parameters).
  /// Gibt ein Map-Objekt mit allen Parametern zurück.
  static Future<Map<String, dynamic>> fetchParameters(
    Uri base, {
    Duration timeout = const Duration(seconds: 8),
  }) async {
    final uri = base.replace(path: '/api/parameters');
    final res = await http.get(uri).timeout(timeout);
    if (res.statusCode != 200) {
      throw Exception('GET /api/parameters failed: ${res.statusCode}');
    }
    final json = jsonDecode(utf8.decode(res.bodyBytes));
    if (json is! Map<String, dynamic>) {
      throw Exception('Invalid JSON response');
    }
    // On successful communication assume this base is valid and cache it.
    _cachedBase = base;
    return json;
  }

  /// Sendet neue Parameter an den ESP (POST /api/parameters).
  /// Gibt true zurück, wenn erfolgreich (Status 200/204).
  static Future<bool> sendParameters(
    Uri base,
    Map<String, String> fields, {
    Duration timeout = const Duration(seconds: 8),
  }) async {
    final uri = base.replace(path: '/api/parameters');
    final res = await http
        .post(
          uri,
          headers: {
            'Content-Type': 'application/x-www-form-urlencoded; charset=utf-8',
          },
          body: fields,
        )
        .timeout(timeout);
    if (res.statusCode == 200 || res.statusCode == 204) {
      _cachedBase = base; // keep fresh on success
    }
    return res.statusCode == 200 || res.statusCode == 204;
  }

  /// Wiederholte Discovery-Schleife: Sucht so lange nach der ESP-URL, bis sie gefunden wird
  /// oder ein Gesamt-Timeout abläuft. Nützlich nach AP→STA-Wechsel.
  /// Gibt die URL zurück oder null, wenn nicht gefunden.
  static Future<Uri?> waitForBase({
    Duration overallTimeout = const Duration(seconds: 60),
    List<Duration>? backoffSchedule,
  }) async {
    final schedule =
        backoffSchedule ??
        const <Duration>[
          Duration(seconds: 1),
          Duration(seconds: 2),
          Duration(seconds: 3),
          Duration(seconds: 5),
          Duration(seconds: 8),
          Duration(seconds: 13),
          Duration(seconds: 21),
        ];

    final sw = Stopwatch()..start();
    var i = 0;
    while (sw.elapsed < overallTimeout) {
      // Use a moderately short per-try discovery timeout to avoid nesting
      // very long waits (findBase itself does multi-round probing).
      final uri = await findBase(discoveryTimeout: const Duration(seconds: 4));
      if (uri != null) return uri;

      // Delay with backoff (but do not exceed the remaining overall time).
      final remaining = overallTimeout - sw.elapsed;
      if (remaining <= Duration.zero) break;
      final wait = schedule[i < schedule.length ? i : schedule.length - 1];
      await Future.delayed(wait <= remaining ? wait : remaining);
      if (i < schedule.length - 1) i++;
    }
    return null;
  }
}
