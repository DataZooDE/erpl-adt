import 'package:flutter/material.dart';

import '../../theme/catalog_theme.dart';
import '../../theme/catalog_tokens.dart';
import '../../theme/escurel_tokens.g.dart';

/// A label and either a plain [value] or a custom [child].
@immutable
class KvEntry {
  final String label;
  final String? value;
  final Widget? child;

  /// Technical identifiers are shown in the monospace face.
  final bool mono;

  const KvEntry(this.label, {this.value, this.child, this.mono = false});
}

/// Key/value lines: muted keys, primary values.
class KvTable extends StatelessWidget {
  final List<KvEntry> entries;
  final double keyWidth;

  const KvTable({super.key, required this.entries, this.keyWidth = 160});

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      mainAxisSize: MainAxisSize.min,
      children: [
        for (final e in entries)
          Padding(
            padding: const EdgeInsets.symmetric(vertical: 3),
            child: Row(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                SizedBox(
                  width: keyWidth,
                  child: Text(e.label,
                      style: EscurelType.fieldLabel.copyWith(color: p.inkMuted)),
                ),
                Expanded(
                  child: e.child ??
                      Text(
                        e.value ?? '',
                        style: (e.mono
                                ? CatalogTheme.monoStyle(context)
                                : EscurelType.body)
                            .copyWith(color: p.ink),
                      ),
                ),
              ],
            ),
          ),
      ],
    );
  }
}
