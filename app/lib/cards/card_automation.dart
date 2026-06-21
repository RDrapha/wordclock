import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import '../main.dart';

class AutomationCard extends StatefulWidget {
  final int enableNightMode; // 0 = aus, 1 = an
  final int onHour;
  final int onMinute;
  final int offHour;
  final int offMinute;
  final ValueChanged<int> onEnableChanged;
  final ValueChanged<int> onOnTimeChanged; // total minutes
  final ValueChanged<int> onOffTimeChanged; // total minutes

  const AutomationCard({
    Key? key,
    required this.enableNightMode,
    required this.onHour,
    required this.onMinute,
    required this.offHour,
    required this.offMinute,
    required this.onEnableChanged,
    required this.onOnTimeChanged,
    required this.onOffTimeChanged,
  }) : super(key: key);

  @override
  State<AutomationCard> createState() => _AutomationCardState();
}

class _AutomationCardState extends State<AutomationCard> {
  late bool _enabled;
  late int _hourOn;
  late int _minuteOn;
  late int _hourOff;
  late int _minuteOff;

  late final FixedExtentScrollController _onHoursController;
  late final FixedExtentScrollController _onMinutesController;
  late final FixedExtentScrollController _offHoursController;
  late final FixedExtentScrollController _offMinutesController;

  @override
  void initState() {
    super.initState();
    _enabled = widget.enableNightMode == 1;
    _hourOn = widget.onHour.clamp(0, 23);
    _minuteOn = widget.onMinute.clamp(0, 59);
    _hourOff = widget.offHour.clamp(0, 23);
    _minuteOff = widget.offMinute.clamp(0, 59);

    _onHoursController = FixedExtentScrollController(initialItem: _hourOn);
    _onMinutesController = FixedExtentScrollController(initialItem: _minuteOn);
    _offHoursController = FixedExtentScrollController(initialItem: _hourOff);
    _offMinutesController = FixedExtentScrollController(
      initialItem: _minuteOff,
    );
  }

  Widget _buildNightTimeBlock({
    required String label,
    required FixedExtentScrollController hourController,
    required FixedExtentScrollController minuteController,
    required int hourCount,
    required int minuteCount,
    required ValueChanged<int>? onHourSelected,
    required ValueChanged<int>? onMinuteSelected,
    VoidCallback? onHourDoubleTap,
    VoidCallback? onMinuteDoubleTap,
    required bool enabled,
    required double labelSpacerWidth,
  }) {
    return Row(
      mainAxisSize: MainAxisSize.min,
      children: [
        SizedBox(
          width: 30,
          child: Text(
            label,
            style: const TextStyle(fontSize: 13, color: Colors.black87),
          ),
        ),
        SizedBox(width: labelSpacerWidth),
        Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            _picker(
              controller: hourController,
              itemCount: hourCount,
              width: 35,
              onSelected: onHourSelected,
              onDoubleTap: onHourDoubleTap,
              enabled: enabled,
            ),
            const Text(
              ':',
              style: TextStyle(fontSize: 18, fontWeight: FontWeight.w700),
            ),
            _picker(
              controller: minuteController,
              itemCount: minuteCount,
              width: 35,
              onSelected: onMinuteSelected,
              onDoubleTap: onMinuteDoubleTap,
              enabled: enabled,
            ),
            const SizedBox(width: 3),
            const Text(
              'Uhr',
              style: TextStyle(fontSize: 13, color: Colors.black54),
            ),
          ],
        ),
      ],
    );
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

  Future<void> _runNightInputFlow(int startIndex) async {
    final steps = <({String title, int min, int max})>[
      (title: 'Einschaltzeit: Stunden eingeben', min: 0, max: 23),
      (title: 'Einschaltzeit: Minuten eingeben', min: 0, max: 59),
      (title: 'Ausschaltzeit: Stunden eingeben', min: 0, max: 23),
      (title: 'Ausschaltzeit: Minuten eingeben', min: 0, max: 59),
    ];

    for (var i = startIndex; i < steps.length; i++) {
      final step = steps[i];
      final current = switch (i) {
        0 => _onHoursController.selectedItem,
        1 => _onMinutesController.selectedItem,
        2 => _offHoursController.selectedItem,
        _ => _offMinutesController.selectedItem,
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
          _hourOn = value;
          _onHoursController.jumpToItem(value);
          try {
            widget.onOnTimeChanged(_hourOn * 60 + _minuteOn);
          } catch (_) {}
          break;
        case 1:
          _minuteOn = value;
          _onMinutesController.jumpToItem(value);
          try {
            widget.onOnTimeChanged(_hourOn * 60 + _minuteOn);
          } catch (_) {}
          break;
        case 2:
          _hourOff = value;
          _offHoursController.jumpToItem(value);
          try {
            widget.onOffTimeChanged(_hourOff * 60 + _minuteOff);
          } catch (_) {}
          break;
        default:
          _minuteOff = value;
          _offMinutesController.jumpToItem(value);
          try {
            widget.onOffTimeChanged(_hourOff * 60 + _minuteOff);
          } catch (_) {}
          break;
      }
      setState(() {});
    }
  }

  @override
  void didUpdateWidget(covariant AutomationCard oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.enableNightMode != widget.enableNightMode) {
      setState(() => _enabled = widget.enableNightMode == 1);
    }
    if (oldWidget.onHour != widget.onHour) {
      _hourOn = widget.onHour.clamp(0, 23);
      try {
        _onHoursController.jumpToItem(_hourOn);
      } catch (_) {}
    }
    if (oldWidget.onMinute != widget.onMinute) {
      _minuteOn = widget.onMinute.clamp(0, 59);
      try {
        _onMinutesController.jumpToItem(_minuteOn);
      } catch (_) {}
    }
    if (oldWidget.offHour != widget.offHour) {
      _hourOff = widget.offHour.clamp(0, 23);
      try {
        _offHoursController.jumpToItem(_hourOff);
      } catch (_) {}
    }
    if (oldWidget.offMinute != widget.offMinute) {
      _minuteOff = widget.offMinute.clamp(0, 59);
      try {
        _offMinutesController.jumpToItem(_minuteOff);
      } catch (_) {}
    }
  }

  Widget _picker({
    required FixedExtentScrollController controller,
    required int itemCount,
    required ValueChanged<int>? onSelected,
    VoidCallback? onDoubleTap,
    double width = 35,
    bool enabled = true,
  }) {
    // Use a larger itemExtent for smoother scrolling, and avoid setState during scroll
    return GestureDetector(
      behavior: HitTestBehavior.opaque,
      onDoubleTap: enabled ? onDoubleTap : null,
      child: NotificationListener<ScrollEndNotification>(
        onNotification: (notification) {
          // Only fire callback when scroll ends
          if (enabled && onSelected != null) {
            final idx = controller.selectedItem;
            onSelected(idx);
          }
          return false;
        },
        child: SizedBox(
          width: width,
          height: 56,
          child: ClipRect(
            child: ListWheelScrollView.useDelegate(
              controller: controller,
              itemExtent: 56,
              perspective: 0.00001,
              overAndUnderCenterOpacity: 0.0,
              physics:
                  enabled
                      ? const FixedExtentScrollPhysics()
                      : const NeverScrollableScrollPhysics(),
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
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Card(
      color: Colors.white,
      elevation: 1,
      shape: RoundedRectangleBorder(
        side: BorderSide(color: Colors.grey.shade200, width: 1),
        borderRadius: BorderRadius.circular(14),
      ),
      child: Padding(
        padding: const EdgeInsets.all(14),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            const Text(
              'Nachtmodus',
              style: TextStyle(
                fontSize: 16,
                fontWeight: FontWeight.w600,
                color: Colors.black87,
              ),
            ),
            const SizedBox(height: 12),

            // Switch + Text
            Padding(
              padding: const EdgeInsets.only(left: 5, right: 2.0),
              child: Row(
                mainAxisAlignment: MainAxisAlignment.spaceBetween,
                children: [
                  Transform.scale(
                    scale: 0.8,
                    child: Switch(
                      value: _enabled,
                      onChanged: (v) {
                        setState(() => _enabled = v);
                        try {
                          widget.onEnableChanged(v ? 1 : 0);
                        } catch (_) {}
                      },
                      activeColor: Colors.blueGrey,
                    ),
                  ),
                  const SizedBox(width: 5),
                  const Expanded(
                    child: Text(
                      'Automatisches Ein/Ausschalten',
                      style: TextStyle(fontSize: 13, color: Colors.black87),
                    ),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 12),

            // Zeit-Picker Zeile mit Opacity
            Padding(
              padding: const EdgeInsets.symmetric(horizontal: 14),
              child: Opacity(
                opacity: _enabled ? 1.0 : 0.4, // ausgegraut, wenn NightMode aus
                child: Table(
                  columnWidths: const {
                    0: FlexColumnWidth(),
                    1: FixedColumnWidth(40),
                    2: FlexColumnWidth(),
                  },
                  defaultVerticalAlignment: TableCellVerticalAlignment.middle,
                  children: [
                    TableRow(
                      children: [
                        Align(
                          alignment: Alignment.center,
                          child: _buildNightTimeBlock(
                            label: 'Ein:',
                            hourController: _onHoursController,
                            minuteController: _onMinutesController,
                            hourCount: 24,
                            minuteCount: 60,
                            onHourSelected:
                                _enabled
                                    ? (i) {
                                      _hourOn = i;
                                      try {
                                        widget.onOnTimeChanged(
                                          _hourOn * 60 + _minuteOn,
                                        );
                                      } catch (_) {}
                                    }
                                    : null,
                            onMinuteSelected:
                                _enabled
                                    ? (i) {
                                      _minuteOn = i;
                                      try {
                                        widget.onOnTimeChanged(
                                          _hourOn * 60 + _minuteOn,
                                        );
                                      } catch (_) {}
                                    }
                                    : null,
                            onHourDoubleTap:
                                _enabled ? () => _runNightInputFlow(0) : null,
                            onMinuteDoubleTap:
                                _enabled ? () => _runNightInputFlow(1) : null,
                            enabled: _enabled,
                            labelSpacerWidth: 4,
                          ),
                        ),
                        const SizedBox.shrink(),
                        Align(
                          alignment: Alignment.center,
                          child: _buildNightTimeBlock(
                            label: 'Aus:',
                            hourController: _offHoursController,
                            minuteController: _offMinutesController,
                            hourCount: 24,
                            minuteCount: 60,
                            onHourSelected:
                                _enabled
                                    ? (i) {
                                      _hourOff = i;
                                      try {
                                        widget.onOffTimeChanged(
                                          _hourOff * 60 + _minuteOff,
                                        );
                                      } catch (_) {}
                                    }
                                    : null,
                            onMinuteSelected:
                                _enabled
                                    ? (i) {
                                      _minuteOff = i;
                                      try {
                                        widget.onOffTimeChanged(
                                          _hourOff * 60 + _minuteOff,
                                        );
                                      } catch (_) {}
                                    }
                                    : null,
                            onHourDoubleTap:
                                _enabled ? () => _runNightInputFlow(2) : null,
                            onMinuteDoubleTap:
                                _enabled ? () => _runNightInputFlow(3) : null,
                            enabled: _enabled,
                            labelSpacerWidth: 4,
                          ),
                        ),
                      ],
                    ),
                  ],
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }

  @override
  void dispose() {
    _onHoursController.dispose();
    _onMinutesController.dispose();
    _offHoursController.dispose();
    _offMinutesController.dispose();
    super.dispose();
  }
}
