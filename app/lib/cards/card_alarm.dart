import 'dart:async';

import 'package:flutter/material.dart';
import 'package:flutter/services.dart';

import '../main.dart';

class AlarmCard extends StatefulWidget {
  final int alarmEnable;
  final ValueChanged<int> onAlarmEnableChanged;
  final ValueChanged<int> onAlarmTimeChanged;
  final ValueChanged<bool>
  onAlarmFinished; // Callback wenn Wecker ausgelöst ist

  const AlarmCard({
    Key? key,
    required this.alarmEnable,
    required this.onAlarmEnableChanged,
    required this.onAlarmTimeChanged,
    required this.onAlarmFinished,
  }) : super(key: key);

  @override
  State<AlarmCard> createState() => _AlarmCardState();
}

class _AlarmCardState extends State<AlarmCard> {
  int _selectedHours = 7;
  int _selectedMinutes = 0;

  late bool _isRunning;
  bool _isFinished = false;
  Timer? _timer;

  late final FixedExtentScrollController _hoursController;
  late final FixedExtentScrollController _minutesController;

  @override
  void initState() {
    super.initState();
    _isRunning = widget.alarmEnable == 1;
    _hoursController = FixedExtentScrollController(initialItem: _selectedHours);
    _minutesController = FixedExtentScrollController(
      initialItem: _selectedMinutes,
    );

    if (_isRunning) _startClockWatcher();
  }

  @override
  void didUpdateWidget(covariant AlarmCard oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.alarmEnable == 1 && widget.alarmEnable == 0 && _isRunning) {
      _stopClockWatcher();
      setState(() {
        _isRunning = false;
        _isFinished = false;
      });
    }
    if (oldWidget.alarmEnable == 0 && widget.alarmEnable == 1 && !_isRunning) {
      setState(() => _isRunning = true);
      _startClockWatcher();
    }
  }

  void _startClockWatcher() {
    _timer?.cancel();
    _timer = Timer.periodic(const Duration(seconds: 1), (_) {
      final now = DateTime.now();
      if (_isRunning &&
          now.hour == _selectedHours &&
          now.minute == _selectedMinutes) {
        _timer?.cancel();
        setState(() {
          _isRunning = false;
          _isFinished = true;
        });
        widget.onAlarmFinished(true);
      }
    });
  }

  void _stopClockWatcher() {
    _timer?.cancel();
    _timer = null;
  }

  void _toggleAlarm() {
    if (_isFinished) {
      setState(() {
        _isFinished = false;
        _isRunning = false;
      });
      widget.onAlarmFinished(false);
      try {
        widget.onAlarmEnableChanged(0);
        widget.onAlarmTimeChanged(0);
      } catch (_) {}
      return;
    }

    if (_isRunning) {
      _stopClockWatcher();
      setState(() => _isRunning = false);
      widget.onAlarmEnableChanged(0);
    } else {
      setState(() {
        _selectedHours = _hoursController.selectedItem;
        _selectedMinutes = _minutesController.selectedItem;
        _isRunning = true;
        _isFinished = false;
      });

      final totalMinutes = _selectedHours * 60 + _selectedMinutes;
      widget.onAlarmEnableChanged(1);
      widget.onAlarmTimeChanged(totalMinutes);
      _startClockWatcher();
    }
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

  Future<void> _runAlarmInputFlow(int startIndex) async {
    final steps = <({String title, int min, int max})>[
      (title: 'Wecker: Stunden eingeben', min: 0, max: 23),
      (title: 'Wecker: Minuten eingeben', min: 0, max: 59),
    ];

    for (var i = startIndex; i < steps.length; i++) {
      final step = steps[i];
      final current =
          i == 0
              ? _hoursController.selectedItem
              : _minutesController.selectedItem;
      final value = await _promptTimeValue(
        title: step.title,
        current: current,
        min: step.min,
        max: step.max,
      );
      if (value == null || !mounted) return;

      if (i == 0) {
        _selectedHours = value;
        _hoursController.jumpToItem(value);
      } else {
        _selectedMinutes = value;
        _minutesController.jumpToItem(value);
      }
      setState(() {});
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
    return GestureDetector(
      behavior: HitTestBehavior.opaque,
      onDoubleTap: enabled ? onDoubleTap : null,
      child: NotificationListener<ScrollEndNotification>(
        onNotification: (notification) {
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
    String buttonText;
    ButtonStyle buttonStyle;

    if (_isRunning) {
      buttonText = 'Deaktivieren';
      buttonStyle = ElevatedButton.styleFrom(
        backgroundColor: Colors.white,
        foregroundColor: Colors.black87,
        minimumSize: const Size(double.infinity, 40),
        side: BorderSide(color: Colors.black26, width: 1),
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
      );
    } else if (_isFinished) {
      buttonText = 'Zurücksetzen';
      buttonStyle = OutlinedButton.styleFrom(
        backgroundColor: Colors.white,
        foregroundColor: Colors.green,
        minimumSize: const Size(double.infinity, 40),
        side: BorderSide(color: Colors.green, width: 1),
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
      );
    } else {
      buttonText = 'Aktivieren';
      buttonStyle = ElevatedButton.styleFrom(
        backgroundColor: Colors.blueGrey,
        foregroundColor: Colors.white,
        minimumSize: const Size(double.infinity, 40),
        shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
      );
    }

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
              'Wecker',
              style: TextStyle(
                fontSize: 16,
                fontWeight: FontWeight.w600,
                color: Colors.black87,
              ),
            ),
            const SizedBox(height: 12),
            Table(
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
                      child: Row(
                        mainAxisSize: MainAxisSize.min,
                        children: [
                          _picker(
                            controller: _hoursController,
                            itemCount: 24,
                            width: 35,
                            onDoubleTap: () => _runAlarmInputFlow(0),
                            onSelected:
                                _isRunning
                                    ? null
                                    : (i) => setState(() => _selectedHours = i),
                            enabled: !_isRunning,
                          ),
                          const Text(
                            ':',
                            style: TextStyle(
                              fontSize: 18,
                              fontWeight: FontWeight.w700,
                            ),
                          ),
                          _picker(
                            controller: _minutesController,
                            itemCount: 60,
                            width: 35,
                            onDoubleTap: () => _runAlarmInputFlow(1),
                            onSelected:
                                _isRunning
                                    ? null
                                    : (i) =>
                                        setState(() => _selectedMinutes = i),
                            enabled: !_isRunning,
                          ),
                          const SizedBox(width: 3),
                          const Text(
                            'Uhr',
                            style: TextStyle(
                              fontSize: 13,
                              color: Colors.black54,
                            ),
                          ),
                        ],
                      ),
                    ),
                    const SizedBox.shrink(),
                    Align(
                      alignment: Alignment.center,
                      child: SizedBox(
                        width: 150,
                        child: ElevatedButton(
                          onPressed: _toggleAlarm,
                          style: buttonStyle,
                          child: Text(buttonText),
                        ),
                      ),
                    ),
                  ],
                ),
              ],
            ),
            const SizedBox(height: 10),
          ],
        ),
      ),
    );
  }

  @override
  void dispose() {
    _timer?.cancel();
    _hoursController.dispose();
    _minutesController.dispose();
    super.dispose();
  }
}
