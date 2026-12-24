import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

import 'bw_view_harness.dart';
import 'fixtures.dart';

void main() {
  testWidgets('an entity without a bw block has no BW tab', (tester) async {
    await pumpEntity(tester, {'id': 'E1', 'domain': 'DDIC', 'object_type': 'TABL'});
    expect(find.widgetWithText(Tab, 'BW'), findsNothing);
    expect(find.byType(Tab), findsNWidgets(4));
  });

  testWidgets('a key figure shows aggregation, exception aggregation and unit',
      (tester) async {
    await pumpEntity(tester, fixture('iobj_price'));
    await openTab(tester, 'BW');

    expect(find.text('InfoObject'), findsOneWidget);
    expect(factValue(tester, 'Aggregation'), 'SUM');
    expect(factValue(tester, 'Exception aggregation'), 'AV0');
    expect(factValue(tester, 'Reference characteristic'), '0CALDAY');
    expect(factValue(tester, 'Unit InfoObject'), '0CURRENCY');
    expect(factValue(tester, 'Decimals'), '2');
    expect(find.text('Inflow'), findsNothing);
    expect(find.textContaining('does not know'), findsNothing);
  });

  testWidgets('a non-cumulative key figure shows its flows and stock coverage',
      (tester) async {
    final json = fixture('iobj_stock');
    final iobj = (json['bw'] as Map)['infoobject'] as Map;
    iobj['fixed_unit'] = 'MON';
    iobj['stock_coverage'] = {'periods': 3, 'demand_keyfigure': 'ZDEMAND'};
    await pumpEntity(tester, json);
    await openTab(tester, 'BW');

    expect(factValue(tester, 'Inflow'), '0D_FC_K_IN');
    expect(factValue(tester, 'Outflow'), '0D_FC_K_OUT');
    expect(factValue(tester, 'Fixed unit'), 'MON');
    expect(factValue(tester, 'Stock coverage periods'), '3');
    expect(factValue(tester, 'Demand key figure'), 'ZDEMAND');
  });

  testWidgets('a characteristic shows compounding, attributes and master data',
      (tester) async {
    final json = fixture('iobj_customer');
    (json['bw'] as Map)['iobj_compounding'] = [
      {'compound_iobj': '0COMP_CODE'}
    ];
    await pumpEntity(tester, json);
    await openTab(tester, 'BW');

    expect(factValue(tester, 'Compounded with'), '0COMP_CODE');
    expect(factValue(tester, 'Master data'), 'Yes');
    expect(factValue(tester, 'Hierarchies'), 'Yes (TIME_DEPENDENT_STRUCTURE)');
    expect(find.text('0D_FC_INDUS'), findsWidgets);
    expect(find.text('navigation · time-dependent'), findsOneWidget);
  });

  testWidgets('an unknown block still has a BW tab that says so', (tester) async {
    await pumpEntity(tester, {
      'id': 'E1',
      'domain': 'BW',
      'object_type': 'DTPA',
      'bw': {
        'dtp_settings': {'dtp_type': 'S'}
      },
    });
    await openTab(tester, 'BW');
    expect(find.textContaining('dtp_settings'), findsOneWidget);
  });

  testWidgets('the Fields tab shows exception aggregation and non-cumulative chips',
      (tester) async {
    await pumpEntity(tester, {
      'id': 'E1',
      'domain': 'BW',
      'object_type': 'ADSO',
      'fields': [
        {
          'name': 'STOCK',
          'aggregation': 'SUM',
          'annotations': {
            'exception_aggregation': {'type': 'LAST', 'ref_characteristic': '0CALDAY'},
            'non_cumulative': true,
          },
        },
        {'name': 'PLAIN'},
      ],
    });
    await openTab(tester, 'Fields');

    expect(find.widgetWithText(Chip, 'EXC: LAST by 0CALDAY'), findsOneWidget);
    expect(find.widgetWithText(Chip, 'non-cumulative'), findsOneWidget);
  });
}
