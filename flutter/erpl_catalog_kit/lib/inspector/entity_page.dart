import 'package:flutter/material.dart';

import 'entity_detail_view.dart';

/// The middle column: everything about one entity on one scrolling page.
///
/// Scrolls by itself and expects a bounded height. Composes [BwSection] for an
/// entity with BW details. Stub: today's detail view.
class EntityPage extends StatelessWidget {
  final String entityId;
  const EntityPage({super.key, required this.entityId});

  @override
  Widget build(BuildContext context) => KeyedSubtree(
        key: const Key('entity-page'),
        child: EntityDetailView(entityId: entityId),
      );
}
