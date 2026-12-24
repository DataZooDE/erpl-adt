// The names and signatures wave 1 of the UI rework builds against. Everything
// is imported through the barrel, so a missing export fails here too.
import 'package:erpl_catalog_kit/erpl_catalog_kit.dart';
import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:go_router/go_router.dart';

import 'bw_view_harness.dart';
import 'fixtures.dart';

const _entity = CatalogObjectTypeCount(domain: 'BW', objectType: 'IOBJ', count: 45);

CatalogSyncRun _run(String id) => CatalogSyncRun.fromJson({'id': id, 'status': 'ok'});

CatalogEdgeRef _edge(String id) => CatalogEdgeRef.fromJson({'id': id});

class _FakeClient implements CatalogClient {
  final calls = <String>[];

  @override
  Future<CatalogSearchPage> search(String query,
          {String mode = 'fts',
          int maxResults = 20,
          int cursor = 0,
          String? domain,
          String? objectType,
          String? objectSubtype,
          bool curatedOnly = false}) async =>
      const CatalogSearchPage(hits: [], hasMore: false);
  @override
  Future<CatalogEntity?> getEntity(String id) async =>
      CatalogEntity.fromJson(fixture('iobj_price'));
  @override
  Future<List<CatalogObjectTypeCount>> objectTypes({String? query}) async => const [
        _entity,
        CatalogObjectTypeCount(domain: 'BW', objectType: 'ADSO', count: 3),
      ];
  @override
  Future<List<CatalogObjectSubtypeCount>> objectSubtypes({String? query}) async => const [
        CatalogObjectSubtypeCount(
            domain: 'BW', objectType: 'ELEM', objectSubtype: 'REP', count: 2),
      ];
  @override
  Future<List<CatalogSyncRun>> syncStatus({int maxResults = 10}) async =>
      [_run('newest'), _run('older')];
  @override
  Future<List<CatalogEdgeRef>> whereUsed(String id, {int maxResults = 50}) async {
    calls.add('whereUsed $id $maxResults');
    return [_edge('used')];
  }

  @override
  Future<List<CatalogEdgeRef>> lineage(String id, {int maxDepth = 5}) async {
    calls.add('lineage $id $maxDepth');
    return [_edge('down')];
  }

  @override
  Future<List<DriverTreeField>> driverTree(String id) async =>
      const [DriverTreeField(name: 'F', formula: 'A + B')];
  @override
  dynamic noSuchMethod(Invocation invocation) =>
      throw UnimplementedError('${invocation.memberName} not stubbed');
}

List<Override> _overrides(CatalogClient client) => [
      catalogConfigProvider.overrideWithValue(
        const CatalogConfig(mcpBaseUrl: 'http://127.0.0.1:1', systemSid: 'A4H'),
      ),
      catalogClientProvider.overrideWithValue(client),
    ];

Future<void> _pump(WidgetTester tester, Widget widget) async {
  tester.view.physicalSize = const Size(1440, 6000);
  tester.view.devicePixelRatio = 1;
  addTearDown(tester.view.reset);
  final router = GoRouter(routes: [
    GoRoute(path: '/', builder: (context, state) => Scaffold(body: widget)),
  ]);
  await tester.pumpWidget(ProviderScope(
    overrides: _overrides(_FakeClient()),
    child: MaterialApp.router(routerConfig: router),
  ));
  await tester.pumpAndSettle();
}

void main() {
  group('widgets', () {
    testWidgets('EntityPage takes an entity id', (tester) async {
      await _pump(tester, const EntityPage(entityId: 'E1'));
      expect(find.byKey(const Key('entity-page')), findsOneWidget);
    });

    testWidgets('EntityRail takes an entity id', (tester) async {
      await _pump(tester, const EntityRail(entityId: 'E1'));
      expect(find.byKey(const Key('entity-rail')), findsOneWidget);
    });

    testWidgets('BwSection shows the BW definition of an entity', (tester) async {
      final entity = CatalogEntity.fromJson(fixture('iobj_price'));
      await _pump(tester, ListView(children: [BwSection(entity: entity)]));
      expect(find.byKey(const Key('bw-section')), findsOneWidget);
      expect(find.text('0CALDAY'), findsOneWidget);
    });

    testWidgets('BwSection is nothing for an entity without BW details',
        (tester) async {
      final entity = CatalogEntity.fromJson({'id': 'E1', 'domain': 'DDIC'});
      await _pump(tester, BwSection(entity: entity));
      expect(find.byKey(const Key('bw-section')), findsNothing);
    });

    testWidgets('CatalogSidebar takes nothing', (tester) async {
      await _pump(tester, const CatalogSidebar());
      expect(find.byKey(const Key('catalog-sidebar')), findsOneWidget);
    });

    testWidgets('DiscoverLayout places three columns', (tester) async {
      await _pump(
          tester,
          const DiscoverLayout(
              left: Text('left'), middle: Text('middle'), right: Text('right')));
      expect(find.byKey(const Key('discover-layout')), findsOneWidget);
      expect(tester.getTopLeft(find.text('left')).dx,
          lessThan(tester.getTopLeft(find.text('middle')).dx));
      expect(tester.getTopLeft(find.text('middle')).dx,
          lessThan(tester.getTopLeft(find.text('right')).dx));
    });

    testWidgets('DiscoverScreen composes page and rail of the selection',
        (tester) async {
      await _pump(tester, const DiscoverScreen(selectedId: 'E1'));
      expect(find.byKey(const Key('discover-layout')), findsOneWidget);
      expect(find.byType(EntityPage), findsOneWidget);
      expect(find.byType(EntityRail), findsOneWidget);
    });

    testWidgets('DiscoverScreen says so when nothing is selected', (tester) async {
      await _pump(tester, const DiscoverScreen());
      expect(find.text('Select an object'), findsOneWidget);
      expect(find.byType(EntityPage), findsNothing);
      expect(find.byType(EntityRail), findsNothing);
    });
  });

  group('providers', () {
    late _FakeClient client;
    late ProviderContainer container;

    setUp(() {
      client = _FakeClient();
      container = ProviderContainer(overrides: _overrides(client));
      addTearDown(container.dispose);
    });

    test('nowProvider is a clock a test can pin', () {
      final pinned = DateTime.utc(2026, 12, 24, 9);
      final other = ProviderContainer(
          overrides: [nowProvider.overrideWithValue(() => pinned)]);
      addTearDown(other.dispose);
      expect(other.read(nowProvider)(), pinned);
      expect(container.read(nowProvider)().year, greaterThan(2000));
    });

    test('the type trees are those of the whole catalog', () async {
      expect((await container.read(typeTreeProvider.future)).first.count, 45);
      expect((await container.read(subtypeTreeProvider.future)).single.objectSubtype,
          'REP');
      expect(container.read(expandedTreeNodesProvider), isEmpty);
    });

    test('every domain has a count, 0 when the catalog has none', () async {
      expect(await container.read(domainCountsProvider.future),
          {'ABAP': 0, 'DDIC': 0, 'CDS': 0, 'BW': 48});
      expect(catalogDomains, ['ABAP', 'DDIC', 'CDS', 'BW']);
    });

    test('latestSyncRunProvider is the newest run', () async {
      expect((await container.read(latestSyncRunProvider.future))!.id, 'newest');
    });

    test('the rail providers are keyed by entity id', () async {
      expect((await container.read(railUsedByProvider('E1').future)).single.id, 'used');
      expect(
          (await container.read(railDownstreamProvider('E1').future)).single.id, 'down');
      expect((await container.read(railDriversProvider('E1').future)).single.name, 'F');
      expect(await container.read(railDependsOnProvider('E1').future), isEmpty);
      expect(client.calls, ['whereUsed E1 500', 'lineage E1 3']);
    });
  });

  testWidgets('openTab brings a section into view where there are no tabs',
      (tester) async {
    await tester.pumpWidget(const MaterialApp(
      home: SingleChildScrollView(
        child: Column(children: [
          SizedBox(height: 2000),
          Text('FIELDS'),
          SizedBox(height: 2000),
          SizedBox(key: Key('bw-section'), height: 100),
        ]),
      ),
    ));
    await openTab(tester, 'Fields');
    expect(tester.getTopLeft(find.text('FIELDS')).dy, lessThan(600));
    await openTab(tester, 'BW');
    expect(tester.getTopLeft(find.byKey(const Key('bw-section'))).dy, lessThan(600));
  });
}
