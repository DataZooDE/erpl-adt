import 'dart:math' as math;

import 'package:erpl_catalog_kit/theme/escurel_tokens.g.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

double _channel(double c) =>
    c <= 0.04045 ? c / 12.92 : math.pow((c + 0.055) / 1.055, 2.4).toDouble();

double _luminance(Color c) =>
    0.2126 * _channel(c.r) + 0.7152 * _channel(c.g) + 0.0722 * _channel(c.b);

double contrast(Color a, Color b) {
  final x = _luminance(a), y = _luminance(b);
  return (math.max(x, y) + 0.05) / (math.min(x, y) + 0.05);
}

/// Every text colour on every background it is meant for.
Map<String, (Color, Color)> _pairs(EscurelPalette p) => {
      'ink on canvas': (p.ink, p.canvas),
      'ink on sidebar': (p.ink, p.sidebar),
      'ink-muted on canvas': (p.inkMuted, p.canvas),
      'ink-muted on sidebar': (p.inkMuted, p.sidebar),
      'ink-muted on neutral-soft': (p.inkMuted, p.neutralSoft),
      'ink-subtle on canvas': (p.inkSubtle, p.canvas),
      'ink-subtle on inset': (p.inkSubtle, p.inset),
      'ink-subtle-on-sidebar on sidebar': (p.inkSubtleOnSidebar, p.sidebar),
      'ink-subtle-on-sidebar on neutral-soft': (p.inkSubtleOnSidebar, p.neutralSoft),
      'primary on canvas': (p.primary, p.canvas),
      'primary on sidebar': (p.primary, p.sidebar),
      'primary pill': (p.primary, p.primarySoft),
      'on-primary on primary': (p.onPrimary, p.primary),
      'success pill': (p.success, p.successSoft),
      'warning pill': (p.warningInk, p.warningSoft),
      'warning on canvas': (p.warning, p.canvas),
      'danger pill': (p.danger, p.dangerSoft),
    };

void main() {
  for (final (name, palette) in [('light', EscurelPalette.light), ('dark', EscurelPalette.dark)]) {
    test('$name text colours meet WCAG AA (4.5:1)', () {
      final failures = [
        for (final e in _pairs(palette).entries)
          if (contrast(e.value.$1, e.value.$2) < 4.5)
            '${e.key}: ${contrast(e.value.$1, e.value.$2).toStringAsFixed(2)}',
      ];
      expect(failures, isEmpty);
    });
  }

  test('plain ink-subtle is too light for the sidebar, hence the sidebar variant', () {
    const p = EscurelPalette.light;
    expect(contrast(p.inkSubtle, p.sidebar), lessThan(4.5));
    expect(contrast(p.inkSubtleOnSidebar, p.sidebar), greaterThanOrEqualTo(4.5));
  });
}
