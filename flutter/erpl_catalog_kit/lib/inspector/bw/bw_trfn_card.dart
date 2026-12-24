import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import '../../theme/catalog_theme.dart';
import '../../widgets/catalog_widgets.dart';
import 'bw_card.dart';

class BwTrfnCard extends StatelessWidget {
  final BwTrfnInfo info;
  const BwTrfnCard({super.key, required this.info});

  static String? _object(String? name, String? type) =>
      name == null || type == null ? name : '$name ($type)';

  /// Formula, constant, lookup or routine: what the rule computes with.
  static String _detail(BwTrfnRule r) => [
        if (r.formula != null) r.formula!,
        if (r.constant != null) "constant '${r.constant}'",
        if (r.lookupObject != null)
          ['lookup', r.lookupType, r.lookupObject].nonNulls.join(' '),
        if (r.routineClass != null || r.routineMethod != null)
          [r.routineClass, r.routineMethod].nonNulls.join('=>'),
      ].join(' · ');

  static String _routine(BwTrfnRoutine r) => [
        r.kind,
        if (r.className != null || r.method != null) [r.className, r.method].nonNulls.join('=>'),
        r.field,
      ].nonNulls.join(' · ');

  @override
  Widget build(BuildContext context) {
    return BwCard(title: 'Transformation', children: [
      if (info.sourceName != null || info.targetName != null)
        FactSheet(entries: [
          MapEntry('Source', _object(info.sourceName, info.sourceType)),
          MapEntry('Target', _object(info.targetName, info.targetType)),
        ]),
      if (info.rules.isNotEmpty) ...[
        BwSectionTitle('Rules (${info.rules.length})'),
        BwTable(
          columns: const ['Target', 'Source', 'Rule', 'Formula / constant / lookup'],
          rows: [
            for (final r in info.rules)
              [
                r.targetFields.join(', '),
                r.sourceFields.join(', '),
                r.kind ?? r.ruleType ?? '',
                _detail(r),
              ],
          ],
        ),
      ],
      if (info.routines.isNotEmpty) ...[
        BwSectionTitle('Routines (${info.routines.length})'),
        for (final routine in info.routines)
          routine.source == null
              ? ListTile(dense: true, title: Text(_routine(routine)))
              : ExpansionTile(
                  dense: true,
                  title: Text(_routine(routine)),
                  expandedCrossAxisAlignment: CrossAxisAlignment.stretch,
                  childrenPadding: const EdgeInsets.all(12),
                  children: [
                    SingleChildScrollView(
                      scrollDirection: Axis.horizontal,
                      child: SelectableText(routine.source!,
                          style: CatalogTheme.monoStyle(context, fontSize: 12)),
                    ),
                  ],
                ),
      ],
    ]);
  }
}
