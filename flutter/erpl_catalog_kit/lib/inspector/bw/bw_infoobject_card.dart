import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import '../../widgets/catalog_widgets.dart';
import 'bw_card.dart';

class BwInfoObjectCard extends StatelessWidget {
  final BwInfoObjectInfo info;
  const BwInfoObjectCard({super.key, required this.info});

  static String? _yesNo(bool? value, [String? detail]) {
    if (value == null) return null;
    if (!value) return 'No';
    return detail == null ? 'Yes' : 'Yes ($detail)';
  }

  @override
  Widget build(BuildContext context) {
    final coverage = info.stockCoverage;
    final textTraits = [
      if (info.textsLanguageDependent == true) 'language-dependent',
      if (info.textsTimeDependent == true) 'time-dependent',
    ].join(', ');
    // FactSheet leaves out what has no value, so a key figure shows no
    // characteristic rows and the other way round.
    return BwCard(title: 'InfoObject', children: [
      FactSheet(entries: [
        MapEntry('InfoObject type', info.iobjType),
        MapEntry('Aggregation', info.aggregation),
        MapEntry('Exception aggregation', info.exceptionAggregation),
        MapEntry('Reference characteristic', info.exceptionRefIobj),
        MapEntry('Unit InfoObject', info.unitIobj),
        MapEntry('Fixed unit', info.fixedUnit),
        MapEntry('Fixed currency', info.fixedCurrency),
        MapEntry('Decimals', info.decimals?.toString()),
        MapEntry('Non-cumulative', info.isNonCumulative ? 'Yes' : null),
        MapEntry('Inflow', info.inflowIobj),
        MapEntry('Outflow', info.outflowIobj),
        MapEntry('Value change', info.valueChangeIobj),
        MapEntry('Stock coverage periods', coverage?.periods?.toString()),
        MapEntry('Stock coverage calculation', coverage?.calculationType),
        MapEntry('Stock key figure', coverage?.stockKeyfigure),
        MapEntry('Demand key figure', coverage?.demandKeyfigure),
        MapEntry('Time granularity', coverage?.timeGranularity),
        MapEntry('Compounded with',
            info.compounding.isEmpty ? null : info.compounding.join(', ')),
        MapEntry('Master data', _yesNo(info.hasMasterData)),
        MapEntry('Texts', _yesNo(info.hasTexts, textTraits.isEmpty ? null : textTraits)),
        MapEntry('Hierarchies', _yesNo(info.hasHierarchies, info.hierarchyTimeDependency)),
      ]),
      if (info.attributes.isNotEmpty) ...[
        const BwSectionTitle('Attributes'),
        BwTable(
          columns: const ['Attribute', 'Kind', 'Navigation name'],
          rows: [
            for (final a in info.attributes)
              [
                a.name,
                [
                  switch (a.type) {
                    'NAV' => 'navigation',
                    'DIS' => 'display',
                    _ => a.type ?? '',
                  },
                  if (a.timeDependent == true) 'time-dependent',
                ].where((s) => s.isNotEmpty).join(' · '),
                a.navName ?? '',
              ],
          ],
        ),
      ],
    ]);
  }
}
