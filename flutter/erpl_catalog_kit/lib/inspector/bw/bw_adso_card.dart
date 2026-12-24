import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import '../../widgets/catalog_widgets.dart';
import 'bw_card.dart';

class BwAdsoCard extends StatelessWidget {
  final BwAdsoSettings settings;
  const BwAdsoCard({super.key, required this.settings});

  @override
  Widget build(BuildContext context) {
    return BwCard(title: 'DataStore settings', children: [
      FactSheet(entries: [
        MapEntry('Model type', settings.modelType),
        for (final row in settings.rows) MapEntry(row.key, row.value),
      ]),
    ]);
  }
}
