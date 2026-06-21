import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import '../main.dart';

class OfflineModeCard extends StatefulWidget {
  final int offlineMode; // 0 = off, 1 = on
  final int utcSecond;
  final int utcMinute;
  final int utcHour;
  final int isConnected; // 0 = AP, 1 = WLAN
  final ValueChanged<int> onOfflineModeChanged;
  final void Function(int hour, int minute, int second) onSetUtcTime;

  const OfflineModeCard({
    Key? key,
    required this.offlineMode,
    required this.utcSecond,
    required this.utcMinute,
    required this.utcHour,
    required this.isConnected,
    required this.onOfflineModeChanged,
    required this.onSetUtcTime,
  }) : super(key: key);

  @override
  State<OfflineModeCard> createState() => _OfflineModeCardState();
}

class _OfflineModeCardState extends State<OfflineModeCard> {
  bool _showManual = false;

  late final FixedExtentScrollController _hoursController;
  late final FixedExtentScrollController _minutesController;
  late final FixedExtentScrollController _secondsController;

  @override
  void initState() {
    super.initState();
    _hoursController = FixedExtentScrollController(initialItem: widget.utcHour);
    _minutesController = FixedExtentScrollController(
      initialItem: widget.utcMinute,
    );
    _secondsController = FixedExtentScrollController(
      initialItem: widget.utcSecond,
    );
  }

  @override
  void didUpdateWidget(covariant OfflineModeCard oldWidget) {
    super.didUpdateWidget(oldWidget);

    if (oldWidget.utcHour != widget.utcHour) {
      try {
        _hoursController.jumpToItem(widget.utcHour.clamp(0, 23));
      } catch (_) {}
    }
    if (oldWidget.utcMinute != widget.utcMinute) {
      try {
        _minutesController.jumpToItem(widget.utcMinute.clamp(0, 59));
      } catch (_) {}
    }
    if (oldWidget.utcSecond != widget.utcSecond) {
      try {
        _secondsController.jumpToItem(widget.utcSecond.clamp(0, 59));
      } catch (_) {}
    }

    // Wenn Offline-Modus ausgeschaltet wird → Manuelle Einstellung schließen
    if (oldWidget.offlineMode == 1 && widget.offlineMode == 0) {
      setState(() => _showManual = false);
    }
  }

  @override
  void dispose() {
    _hoursController.dispose();
    _minutesController.dispose();
    _secondsController.dispose();
    super.dispose();
  }

  Future<int?> _promptTimeValue({
    required String title,
    required int current,
    required int min,
    required int max,
  }) async {
    final controller = TextEditingController(text: current.toString());
    final value = await showDialog<int>(
      context: context,
      builder:
          (ctx) => ResponsiveDialog(
            child: AlertDialog(
              icon: const Icon(Icons.schedule, color: Colors.blueGrey),
              title: Text(title),
              content: TextField(
                controller: controller,
                autofocus: true,
                keyboardType: TextInputType.number,
                inputFormatters: [FilteringTextInputFormatter.digitsOnly],
                decoration: InputDecoration(hintText: '$min-$max'),
              ),
              actions: [
                OutlinedButton(
                  style: OutlinedButton.styleFrom(
                    foregroundColor: Colors.black87,
                    minimumSize: const Size(110, 40),
                    side: BorderSide(color: Colors.black26, width: 1),
                    shape: RoundedRectangleBorder(
                      borderRadius: BorderRadius.circular(8),
                    ),
                  ),
                  onPressed: () => Navigator.of(ctx).pop(),
                  child: const Text('Abbrechen'),
                ),
                ElevatedButton(
                  style: ElevatedButton.styleFrom(
                    backgroundColor: Colors.blueGrey,
                    foregroundColor: Colors.white,
                    minimumSize: const Size(110, 40),
                    shape: RoundedRectangleBorder(
                      borderRadius: BorderRadius.circular(8),
                    ),
                  ),
                  onPressed: () {
                    final parsed = int.tryParse(controller.text.trim());
                    if (parsed == null || parsed < min || parsed > max) return;
                    Navigator.of(ctx).pop(parsed);
                  },
                  child: const Text('OK'),
                ),
              ],
            ),
          ),
    );
    controller.dispose();
    return value;
  }

  Future<void> _runOfflineInputFlow(int startIndex) async {
    final steps = <({String title, int min, int max})>[
      (title: 'Aktuelle Uhrzeit: Stunden eingeben', min: 0, max: 23),
      (title: 'Aktuelle Uhrzeit: Minuten eingeben', min: 0, max: 59),
      (title: 'Aktuelle Uhrzeit: Sekunden eingeben', min: 0, max: 59),
    ];

    for (var i = startIndex; i < steps.length; i++) {
      final step = steps[i];
      final current = switch (i) {
        0 => _hoursController.selectedItem % 24,
        1 => _minutesController.selectedItem % 60,
        _ => _secondsController.selectedItem % 60,
      };
      final value = await _promptTimeValue(
        title: step.title,
        current: current,
        min: step.min,
        max: step.max,
      );
      if (value == null || !mounted) return;

      switch (i) {
        case 0:
          _hoursController.jumpToItem(value);
          break;
        case 1:
          _minutesController.jumpToItem(value);
          break;
        default:
          _secondsController.jumpToItem(value);
          break;
      }
      setState(() {});
    }
  }

  Widget _wheel({
    required FixedExtentScrollController controller,
    required int itemCount,
    VoidCallback? onDoubleTap,
    double width = 70,
  }) {
    return GestureDetector(
      behavior: HitTestBehavior.opaque,
      onDoubleTap: onDoubleTap,
      child: SizedBox(
        width: width,
        height: 50,
        child: ClipRRect(
          borderRadius: BorderRadius.circular(8),
          child: ListWheelScrollView.useDelegate(
            controller: controller,
            itemExtent: 50,
            perspective: 0.00001,
            overAndUnderCenterOpacity: 0.0,
            physics: const FixedExtentScrollPhysics(),
            childDelegate: ListWheelChildBuilderDelegate(
              childCount: itemCount,
              builder:
                  (context, index) => Center(
                    child: Text(
                      index.toString().padLeft(2, '0'),
                      style: const TextStyle(
                        fontSize: 18,
                        fontWeight: FontWeight.w600,
                        color: Colors.black87,
                      ),
                    ),
                  ),
            ),
          ),
        ),
      ),
    );
  }

  void _applyManual() {
    final int hour = _hoursController.selectedItem % 24;
    final int minute = _minutesController.selectedItem % 60;
    final int second = _secondsController.selectedItem % 60;

    try {
      widget.onSetUtcTime(hour, minute, second);
    } catch (_) {}
  }

  void _useSystemTime() {
    final now = DateTime.now();
    try {
      widget.onSetUtcTime(now.hour, now.minute, now.second);
    } catch (_) {}
  }

  @override
  Widget build(BuildContext context) {
    final enabled = widget.offlineMode == 1;
    final isApMode = widget.isConnected == 0;

    return Card(
      color: Colors.white,
      elevation: 0,
      shape: RoundedRectangleBorder(
        side: BorderSide(color: Colors.grey.shade200, width: 1),
        borderRadius: BorderRadius.circular(16),
      ),
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Offline-Modus',
              style: TextStyle(
                fontSize: 17,
                fontWeight: FontWeight.w600,
                color: Colors.black87,
              ),
            ),

            const SizedBox(height: 14),

            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Transform.scale(
                  scale: 0.85,
                  child: Switch(
                    value: enabled,
                    onChanged:
                        isApMode
                            ? null // Im AP-Modus nicht bedienbar
                            : (v) {
                              widget.onOfflineModeChanged(v ? 1 : 0);
                              setState(() {
                                if (!v) _showManual = false;
                              });
                            },
                    activeColor: Colors.blueGrey,
                  ),
                ),
                const SizedBox(width: 6),
                const Expanded(
                  child: Text(
                    'WordClock offline betreiben',
                    style: TextStyle(fontSize: 14, color: Colors.black87),
                  ),
                ),
              ],
            ),

            const SizedBox(height: 16),

            // ------------------------
            // Buttons (getauschte Styles)
            // ------------------------
            Row(
              children: [
                // ---------------------------------------------------
                // Manuelle Eingabe → WEISSER Button, SCHWARZER Text
                // ---------------------------------------------------
                Expanded(
                  child: SizedBox(
                    height: 44,
                    child: OutlinedButton(
                      onPressed:
                          enabled
                              ? () => setState(() => _showManual = true)
                              : null,
                      style: ButtonStyle(
                        animationDuration: Duration.zero,

                        // ❗ Gleich wie beim Löschen-Button
                        backgroundColor: MaterialStateProperty.resolveWith((s) {
                          if (s.contains(MaterialState.disabled))
                            return Colors.grey[100];
                          return null; // wichtig: kein Weiß setzen → sonst wirkt der Rand schwächer
                        }),
                        foregroundColor: MaterialStateProperty.resolveWith((s) {
                          if (s.contains(MaterialState.disabled))
                            return Colors.grey[500];
                          return Colors.black87;
                        }),

                        // ❗ KEIN eigener Rand! → Flutter setzt denselben Rand wie beim Löschen-Button
                        shape: MaterialStateProperty.all(
                          RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(10),
                          ),
                        ),
                      ),
                      child: const FittedBox(
                        fit: BoxFit.scaleDown,
                        child: Text(
                          'Manuelle\nEingabe',
                          textAlign: TextAlign.center,
                          maxLines: 2,
                          overflow: TextOverflow.fade,
                        ),
                      ),
                    ),
                  ),
                ),

                const SizedBox(width: 10),

                // ---------------------------------------------------
                // Systemzeit verwenden → BLUEGREY Button, WEIßE Schrift
                // ---------------------------------------------------
                Expanded(
                  child: SizedBox(
                    height: 44,
                    child: ElevatedButton(
                      onPressed:
                          enabled
                              ? () {
                                _useSystemTime();
                                setState(() => _showManual = false);
                              }
                              : null,
                      style: ButtonStyle(
                        animationDuration: Duration.zero,
                        backgroundColor: MaterialStateProperty.resolveWith((s) {
                          if (s.contains(MaterialState.disabled))
                            return Colors.grey[300];
                          return Colors.blueGrey;
                        }),
                        foregroundColor: MaterialStateProperty.resolveWith((s) {
                          if (s.contains(MaterialState.disabled))
                            return Colors.grey[600];
                          return Colors.white;
                        }),
                        shape: MaterialStateProperty.all(
                          RoundedRectangleBorder(
                            borderRadius: BorderRadius.circular(10),
                          ),
                        ),
                      ),
                      child: const FittedBox(
                        fit: BoxFit.scaleDown,
                        child: Text(
                          'Systemzeit\nverwenden',
                          textAlign: TextAlign.center,
                          maxLines: 2,
                          overflow: TextOverflow.fade,
                        ),
                      ),
                    ),
                  ),
                ),
              ],
            ),

            const SizedBox(height: 16),

            // ------------------------
            // Manuelle Einstellung
            // ------------------------
            if (_showManual && enabled)
              Container(
                width: double.infinity,
                padding: const EdgeInsets.all(16),
                decoration: BoxDecoration(
                  color: Colors.grey[100],
                  borderRadius: BorderRadius.circular(12),
                ),
                child: Column(
                  children: [
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        Column(
                          children: [
                            const Text(
                              'Std',
                              style: TextStyle(color: Colors.black54),
                            ),
                            _wheel(
                              controller: _hoursController,
                              itemCount: 24,
                              onDoubleTap: () => _runOfflineInputFlow(0),
                            ),
                          ],
                        ),
                        const SizedBox(width: 12),
                        Column(
                          children: [
                            const Text(
                              'Min',
                              style: TextStyle(color: Colors.black54),
                            ),
                            _wheel(
                              controller: _minutesController,
                              itemCount: 60,
                              onDoubleTap: () => _runOfflineInputFlow(1),
                            ),
                          ],
                        ),
                        const SizedBox(width: 12),
                        Column(
                          children: [
                            const Text(
                              'Sek',
                              style: TextStyle(color: Colors.black54),
                            ),
                            _wheel(
                              controller: _secondsController,
                              itemCount: 60,
                              onDoubleTap: () => _runOfflineInputFlow(2),
                            ),
                          ],
                        ),
                      ],
                    ),

                    const SizedBox(height: 16),

                    SizedBox(
                      width: double.infinity,
                      height: 44,
                      child: ElevatedButton(
                        onPressed: _applyManual,
                        style: ButtonStyle(
                          animationDuration: Duration.zero,
                          backgroundColor: MaterialStateProperty.all(
                            Colors.blueGrey,
                          ),
                          foregroundColor: MaterialStateProperty.all(
                            Colors.white,
                          ),
                          shape: MaterialStateProperty.all(
                            RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(10),
                            ),
                          ),
                        ),
                        child: const Text('Übernehmen'),
                      ),
                    ),
                  ],
                ),
              ),
          ],
        ),
      ),
    );
  }
}
