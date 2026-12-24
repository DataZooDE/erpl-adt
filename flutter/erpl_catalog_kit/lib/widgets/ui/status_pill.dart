import 'package:flutter/material.dart';

import '../../theme/catalog_tokens.dart';

enum StatusKind { success, warning, danger, neutral, primary }

/// A soft, bordered pill with a status dot, like Escurel's activity pill.
class StatusPill extends StatelessWidget {
  static const fillKey = Key('status-pill-fill');
  static const dotKey = Key('status-pill-dot');

  final StatusKind kind;
  final String label;

  const StatusPill({super.key, required this.kind, required this.label});

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    final (dot, text, fill, border) = switch (kind) {
      StatusKind.success => (p.successDot, p.success, p.successSoft, p.successBorder),
      StatusKind.warning => (p.warningDot, p.warningInk, p.warningSoft, p.warningBorder),
      StatusKind.danger => (p.danger, p.danger, p.dangerSoft, p.dangerBorder),
      StatusKind.neutral => (p.inkSubtle, p.inkMuted, p.neutralSoft, p.lineStrong),
      StatusKind.primary => (p.primary, p.primary, p.primarySoft, p.primaryBorder),
    };
    return Container(
      key: fillKey,
      padding: const EdgeInsets.symmetric(horizontal: 9, vertical: 3),
      decoration: BoxDecoration(
        color: fill,
        border: Border.all(color: border),
        borderRadius: BorderRadius.circular(999),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          Container(
            key: dotKey,
            width: 7,
            height: 7,
            decoration: BoxDecoration(color: dot, shape: BoxShape.circle),
          ),
          const SizedBox(width: 6),
          Flexible(
            child: Text(
              label,
              overflow: TextOverflow.ellipsis,
              style: TextStyle(color: text, fontSize: 11.5, fontWeight: FontWeight.w500),
            ),
          ),
        ],
      ),
    );
  }
}
