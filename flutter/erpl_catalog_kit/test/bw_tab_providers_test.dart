import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

import 'bw_view_harness.dart';
import 'fixtures.dart';

Map<String, dynamic> _entity(Map<String, dynamic> bw) =>
    {'id': 'E1', 'domain': 'BW', 'object_type': 'X', 'bw': bw};

void main() {
  testWidgets('an ADSO shows its model type and settings', (tester) async {
    await pumpEntity(tester, fixture('adso'));
    await openTab(tester, 'BW');

    expect(find.text('DataStore settings'), findsOneWidget);
    expect(factValue(tester, 'Model type'), 'standard');
    expect(factValue(tester, 'Activate data'), 'Yes');
    expect(factValue(tester, 'Planning mode'), 'No');
    expect(find.textContaining('does not know'), findsNothing);
  });

  testWidgets('a CompositeProvider shows nodes, inputs and mappings', (tester) async {
    await pumpEntity(tester, fixture('hcpr'));
    await openTab(tester, 'BW');

    expect(find.text('CompositeProvider'), findsOneWidget);
    expect(find.text('U1 (union, default)'), findsOneWidget);
    expect(find.text('ZSDR01'), findsWidgets);
    expect(find.text('U1.ADSO.2'), findsOneWidget);
    expect(find.text('ZDOCTYPE'), findsWidgets);
  });

  testWidgets('the mapping filter narrows the mapping table', (tester) async {
    await pumpEntity(tester, fixture('hcpr'));
    await openTab(tester, 'BW');
    expect(find.text('0CALMONTH'), findsWidgets);

    await tester.enterText(find.byType(TextField), 'doctype');
    await tester.pumpAndSettle();

    expect(find.text('0CALMONTH'), findsNothing);
    expect(find.text('ZDOCTYPE'), findsWidgets);
  });

  testWidgets('joins and constant mappings are shown', (tester) async {
    await pumpEntity(
        tester,
        _entity({
          'hcpr_nodes': [
            {
              'node': 'J1',
              'node_type': 'join',
              'joins': [
                {
                  'joinType': 'leftOuter',
                  'cardinality': 'CN_1',
                  'left_fields': ['CUSTOMER'],
                  'right_fields': ['0CUSTOMER'],
                }
              ],
            }
          ],
          'hcpr_mappings': [
            {'node': 'J1', 'input': 'A', 'target_field': 'FLAG', 'constant': 'X'},
            {'node': 'J1', 'input': 'A', 'target_field': 'NOTHING', 'is_null': true},
          ],
        }));
    await openTab(tester, 'BW');

    expect(find.textContaining('CUSTOMER = 0CUSTOMER'), findsOneWidget);
    expect(find.textContaining('leftOuter'), findsOneWidget);
    expect(find.text("constant 'X'"), findsOneWidget);
    expect(find.text('null'), findsOneWidget);
  });

  testWidgets('a transformation shows rules, routines and the incomplete warning',
      (tester) async {
    await pumpEntity(tester, fixture('trfn'));
    await openTab(tester, 'BW');

    expect(find.text('Transformation'), findsOneWidget);
    expect(factValue(tester, 'Source'), 'ZRSDS_ERP (RSDS)');
    expect(factValue(tester, 'Target'), 'ZADSO_STAGE (ADSO)');
    expect(find.text('AMOUNT, WAERS'), findsOneWidget);
    expect(find.text('SOURCE_FIELDS-AMOUNT * 1.19'), findsOneWidget);
    expect(find.text("constant 'X'"), findsOneWidget);
    expect(find.text('lookup IOBJ 0MATERIAL'), findsOneWidget);
    expect(find.text('start · ZCL_TRFN_ROUTINE=>START_FORM'), findsOneWidget);

    expect(find.text('This object has parts this erpl-adt version does not know'),
        findsOneWidget);
    expect(find.textContaining('newerFlag'), findsOneWidget);
    expect(find.textContaining('source.segment.element@newAttr'), findsOneWidget);
    // The header says so on every tab.
    expect(find.text('Incomplete'), findsOneWidget);
  });

  testWidgets('routine source is shown when expanded', (tester) async {
    await pumpEntity(
        tester,
        _entity({
          'trfn_routines': [
            {'kind': 'start', 'abap_source': 'METHOD start.\nENDMETHOD.'}
          ],
        }));
    await openTab(tester, 'BW');
    expect(find.textContaining('METHOD start.'), findsNothing);

    await tester.tap(find.byType(ExpansionTile));
    await tester.pumpAndSettle();

    expect(find.textContaining('METHOD start.'), findsOneWidget);
  });

  testWidgets('a truncated list of unknown parts says how many more', (tester) async {
    await pumpEntity(
        tester,
        _entity({
          'schema_complete': false,
          'unknown_parts': ['a@b'],
          'unknown_parts_total': 4,
        }));
    await openTab(tester, 'BW');
    expect(find.text('… and 3 more'), findsOneWidget);
  });
}
