import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import '../../theme/catalog_theme.dart';
import '../../theme/catalog_tokens.dart';

Color _warningColor(BuildContext context) =>
    Theme.of(context).extension<CatalogTokens>()?.warning ??
    Theme.of(context).colorScheme.error;

/// Header badge: the definition shown is not the whole definition.
class BwIncompleteBadge extends StatelessWidget {
  const BwIncompleteBadge({super.key});

  @override
  Widget build(BuildContext context) {
    return Chip(
      avatar: Icon(Icons.warning_amber, size: 14, color: _warningColor(context)),
      label: const Text('Incomplete', style: TextStyle(fontSize: 11)),
      visualDensity: VisualDensity.compact,
    );
  }
}

/// Names what was not understood, so the cards below do not look complete.
class BwIncompleteNotice extends StatelessWidget {
  final BwDetails details;
  const BwIncompleteNotice({super.key, required this.details});

  @override
  Widget build(BuildContext context) {
    final color = _warningColor(context);
    final more = details.unknownPartsTotal - details.unknownParts.length;
    return Container(
      margin: const EdgeInsets.only(bottom: 12),
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: color.withValues(alpha: 0.1),
        borderRadius: BorderRadius.circular(8),
        border: Border.all(color: color),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Text('This object has parts this erpl-adt version does not know',
              style: Theme.of(context).textTheme.titleSmall),
          const SizedBox(height: 4),
          for (final part in details.unknownParts)
            SelectableText(part, style: CatalogTheme.monoStyle(context, fontSize: 12)),
          if (more > 0) Text('… and $more more'),
        ],
      ),
    );
  }
}
