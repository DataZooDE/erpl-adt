import 'package:flutter/material.dart';

import '../../client/catalog_models.dart';
import 'bw_tab.dart';

/// What the BW definition of an entity says, as part of its page.
///
/// Does not scroll: it takes the height it needs inside the page's scroll view.
/// Draws nothing (and carries no key) for an entity without BW details.
/// Stub: today's BW tab.
class BwSection extends StatelessWidget {
  final CatalogEntity entity;
  const BwSection({super.key, required this.entity});

  @override
  Widget build(BuildContext context) {
    final details = entity.bw;
    if (details == null) return const SizedBox.shrink();
    return KeyedSubtree(
      key: const Key('bw-section'),
      child: BwTab(details: details),
    );
  }
}
