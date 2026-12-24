import 'package:erpl_catalog_kit/erpl_catalog_kit.dart';
import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:flutter_test/flutter_test.dart';

class _OneEntityClient implements CatalogClient {
  final CatalogEntity entity;
  _OneEntityClient(this.entity);
  @override
  Future<CatalogEntity?> getEntity(String id) async => entity;
  @override
  Future<List<CatalogEdgeRef>> whereUsed(String id, {int maxResults = 50}) async => [];
  @override
  Future<List<CatalogEdgeRef>> lineage(String id, {int maxDepth = 5}) async => [];
  @override
  Future<List<DriverTreeField>> driverTree(String id) async => [];
  @override
  dynamic noSuchMethod(Invocation invocation) =>
      throw UnimplementedError('${invocation.memberName} not stubbed');
}

/// Shows the detail view of one `catalog_get` answer, tall enough that every
/// card is built.
Future<void> pumpEntity(WidgetTester tester, Map<String, dynamic> json) async {
  tester.view.physicalSize = const Size(1200, 6000);
  tester.view.devicePixelRatio = 1;
  addTearDown(tester.view.reset);
  final entity = CatalogEntity.fromJson(json);
  final router = buildCatalogRouter(initialLocation: '/entity/${entity.id}');
  await tester.pumpWidget(ProviderScope(
    overrides: [
      catalogConfigProvider.overrideWithValue(
        const CatalogConfig(mcpBaseUrl: 'http://127.0.0.1:1', systemSid: 'A4H'),
      ),
      catalogClientProvider.overrideWithValue(_OneEntityClient(entity)),
    ],
    child: MaterialApp.router(routerConfig: router),
  ));
  await tester.pumpAndSettle();
}

Future<void> openTab(WidgetTester tester, String label) async {
  await tester.tap(find.ancestor(of: find.textContaining(label), matching: find.byType(Tab)));
  await tester.pumpAndSettle();
}

/// The value a fact sheet shows next to [label]; null when there is no such row.
String? factValue(WidgetTester tester, String label) {
  for (final table in tester.widgetList<Table>(find.byType(Table))) {
    for (final row in table.children) {
      final name = _padded(row.children.first);
      if (name is Text && name.data == label) {
        return (_padded(row.children.last) as SelectableText).data;
      }
    }
  }
  return null;
}

Widget? _padded(Widget cell) => cell is Padding ? cell.child : cell;
