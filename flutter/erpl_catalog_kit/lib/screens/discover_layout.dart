import 'package:flutter/material.dart';

import '../inspector/entity_page.dart';
import '../inspector/entity_rail.dart';

/// The three columns of Discover. Every slot gets a bounded height.
/// Stub: fixed widths, no collapsing on narrow screens.
class DiscoverLayout extends StatelessWidget {
  final Widget left;
  final Widget middle;
  final Widget right;
  const DiscoverLayout({
    super.key,
    required this.left,
    required this.middle,
    required this.right,
  });

  @override
  Widget build(BuildContext context) => Row(
        key: const Key('discover-layout'),
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          SizedBox(width: 280, child: left),
          Expanded(child: middle),
          SizedBox(width: 300, child: right),
        ],
      );
}

/// Discover, with [selectedId] open beside the results (routes `/` and
/// `/entity/:id`). Stub: the left column is a placeholder.
class DiscoverScreen extends StatelessWidget {
  final String? selectedId;
  const DiscoverScreen({super.key, this.selectedId});

  @override
  Widget build(BuildContext context) {
    final id = selectedId;
    return DiscoverLayout(
      left: const SizedBox.shrink(),
      middle: id == null
          ? const Center(child: Text('Select an object'))
          : EntityPage(key: ValueKey(id), entityId: id),
      right: id == null
          ? const SizedBox.shrink()
          : EntityRail(key: ValueKey(id), entityId: id),
    );
  }
}
