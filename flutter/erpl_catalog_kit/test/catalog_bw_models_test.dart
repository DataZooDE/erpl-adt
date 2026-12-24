import 'package:erpl_catalog_kit/erpl_catalog_kit.dart';
import 'package:flutter_test/flutter_test.dart';

import 'fixtures.dart';

CatalogEntity _entity(String name) => CatalogEntity.fromJson(fixture(name));

void main() {
  group('CatalogEntity.bw', () {
    test('is null without a bw block', () {
      final entity = CatalogEntity.fromJson({'id': 'a', 'domain': 'DDIC'});
      expect(entity.bw, isNull);
    });

    test('is null when the block is not an object', () {
      expect(CatalogEntity.fromJson({'bw': 'nonsense'}).bw, isNull);
    });

    test('ignores unknown keys and keeps missing values null', () {
      final bw = CatalogEntity.fromJson({
        'bw': {
          'infoobject': {'iobj_type': 'KYF', 'brand_new': 1},
          'brand_new_block': [1, 2],
        },
      }).bw!;
      expect(bw.infoObject!.iobjType, 'KYF');
      expect(bw.infoObject!.aggregation, isNull);
      expect(bw.infoObject!.decimals, isNull);
      expect(bw.infoObject!.compounding, isEmpty);
      expect(bw.infoObject!.attributes, isEmpty);
      expect(bw.adso, isNull);
      expect(bw.hcpr, isNull);
      expect(bw.trfn, isNull);
      expect(bw.schemaComplete, isTrue);
      expect(bw.unknownParts, isEmpty);
    });

    test('tolerates wrong types', () {
      final bw = CatalogEntity.fromJson({
        'bw': {
          'infoobject': {'iobj_type': 7, 'decimals': 'two', 'has_texts': 'yes'},
          'iobj_attributes': 'none',
          'hcpr_inputs': [1, null],
          'trfn_rules': [
            {'source_fields': 'MATNR'}
          ],
          'unknown_parts': null,
        },
      }).bw!;
      expect(bw.infoObject!.decimals, isNull);
      expect(bw.infoObject!.hasTexts, isNull);
      expect(bw.infoObject!.attributes, isEmpty);
      expect(bw.hcpr!.inputs, isEmpty);
      expect(bw.trfn!.rules.single.sourceFields, isEmpty);
    });
  });

  group('InfoObject', () {
    test('reads a key figure with exception aggregation and unit', () {
      final iobj = _entity('iobj_price').bw!.infoObject!;
      expect(iobj.aggregation, 'SUM');
      expect(iobj.exceptionAggregation, 'AV0');
      expect(iobj.exceptionRefIobj, '0CALDAY');
      expect(iobj.unitIobj, '0CURRENCY');
      expect(iobj.decimals, 2);
      expect(iobj.isNonCumulative, isFalse);
    });

    test('reads non-cumulative flows and stock coverage', () {
      final iobj = _entity('iobj_stock').bw!.infoObject!;
      expect(iobj.isNonCumulative, isTrue);
      expect(iobj.inflowIobj, '0D_FC_K_IN');
      expect(iobj.outflowIobj, '0D_FC_K_OUT');

      final coverage = CatalogEntity.fromJson({
        'bw': {
          'infoobject': {
            'stock_coverage': {'periods': 3, 'stock_keyfigure': 'S', 'demand_keyfigure': 'D'}
          }
        }
      }).bw!.infoObject!.stockCoverage!;
      expect(coverage.periods, 3);
      expect(coverage.stockKeyfigure, 'S');
      expect(coverage.demandKeyfigure, 'D');
      expect(coverage.timeGranularity, isNull);
    });

    test('reads attributes, compounding and master data flags', () {
      final iobj = _entity('iobj_customer').bw!.infoObject!;
      expect(iobj.attributes.first.name, '0D_FC_INDUS');
      expect(iobj.attributes.first.type, 'NAV');
      expect(iobj.attributes.first.timeDependent, isTrue);
      expect(iobj.attributes.first.navName, '0D_FC_CUST__0D_FC_INDUS');
      expect(iobj.hasMasterData, isTrue);
      expect(iobj.hasHierarchies, isTrue);

      final compounded = CatalogEntity.fromJson({
        'bw': {
          'infoobject': {'iobj_type': 'CHA'},
          'iobj_compounding': [
            {'compound_iobj': '0COMP_CODE', 'ordinal': 0}
          ]
        }
      }).bw!;
      expect(compounded.infoObject!.compounding, ['0COMP_CODE']);
    });
  });

  group('providers and transformations', () {
    test('reads ADSO settings', () {
      final adso = _entity('adso').bw!.adso!;
      expect(adso.modelType, 'standard');
      expect(adso.rows, contains(predicate<MapEntry<String, String>>(
          (e) => e.key == 'Write change log' && e.value == 'Yes')));
    });

    test('reads CompositeProvider nodes, inputs, mappings and joins', () {
      final hcpr = _entity('hcpr').bw!.hcpr!;
      expect(hcpr.nodes.single.name, 'U1');
      expect(hcpr.nodes.single.type, 'union');
      expect(hcpr.inputs.map((i) => i.provider), ['ZSDR01', 'ZSDR02']);
      expect(hcpr.mappings.first.target, '0CALDAY');
      expect(hcpr.mappings.first.source, '0CALDAY');

      final join = CatalogEntity.fromJson({
        'bw': {
          'hcpr_nodes': [
            {
              'node': 'J1',
              'node_type': 'join',
              'joins': [
                {
                  'joinType': 'leftOuter',
                  'left_fields': ['A'],
                  'right_fields': ['B']
                }
              ]
            }
          ]
        }
      }).bw!.hcpr!.nodes.single.joins.single;
      expect(join.leftFields, ['A']);
      expect(join.rightFields, ['B']);
      expect(join.properties['joinType'], 'leftOuter');
    });

    test('reads transformation rules, routines and the incomplete flag', () {
      final bw = _entity('trfn').bw!;
      expect(bw.trfn!.sourceName, 'ZRSDS_ERP');
      expect(bw.trfn!.rules, hasLength(6));
      expect(bw.trfn!.rules[2].formula, 'SOURCE_FIELDS-AMOUNT * 1.19');
      expect(bw.trfn!.rules[2].sourceFields, ['AMOUNT', 'WAERS']);
      expect(bw.trfn!.rules[5].lookupObject, '0MATERIAL');
      expect(bw.trfn!.routines.last.method, 'MAP_FIELD');
      expect(bw.schemaComplete, isFalse);
      expect(bw.unknownParts, ['newerFlag', 'source.segment.element@newAttr']);
      expect(bw.unknownPartsTotal, 2);
    });
  });

  group('field annotations', () {
    // catalog_get sends an object for BW fields and a list of lines for CDS.
    test('an annotation object is read, not a parse error', () {
      final field = _entity('iobj_price').fields.single;
      expect(field.exceptionAggregation, 'AV0 by 0CALDAY');
      expect(field.nonCumulative, isFalse);
      expect(field.annotations, isNull);
    });

    test('non_cumulative is read', () {
      final field = CatalogFieldRef.fromJson({
        'name': 'S',
        'annotations': {'non_cumulative': true}
      });
      expect(field.nonCumulative, isTrue);
      expect(field.exceptionAggregation, isNull);
    });

    test('annotation lines stay lines', () {
      final field = CatalogFieldRef.fromJson({
        'name': 'S',
        'annotations': ['@Semantics.amount: true']
      });
      expect(field.annotations, ['@Semantics.amount: true']);
    });
  });
}
