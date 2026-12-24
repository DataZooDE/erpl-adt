import 'package:flutter/material.dart';

/// The right column: provenance and relationships of one entity.
///
/// Scrolls by itself and expects a bounded height. Stub: empty.
class EntityRail extends StatelessWidget {
  final String entityId;
  const EntityRail({super.key, required this.entityId});

  @override
  Widget build(BuildContext context) =>
      const SizedBox.shrink(key: Key('entity-rail'));
}
