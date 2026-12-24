import 'package:erpl_catalog_kit/erpl_catalog_kit.dart';
import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:flutter_test/flutter_test.dart';

const _run = {'mode': 'incremental', 'scope': 'infoarea:Z', 'added': 3, 'changed': 1, 'removed': 0, 'status': 'ok'};

class _RunsClient implements CatalogClient {
  final List<CatalogSyncRun> runs;
  _RunsClient(this.runs);
  @override
  Future<List<CatalogSyncRun>> syncStatus({int maxResults = 10}) async => runs;
  @override
  Future<CatalogStats> stats() async => CatalogStats.fromJson(const {});
  @override
  dynamic noSuchMethod(Invocation invocation) =>
      throw UnimplementedError('${invocation.memberName} not stubbed');
}

Future<void> _show(WidgetTester tester, Map<String, dynamic> run) async {
  final router = buildCatalogRouter(initialLocation: '/admin/sync');
  await tester.pumpWidget(ProviderScope(
    overrides: [
      catalogConfigProvider.overrideWithValue(
        const CatalogConfig(mcpBaseUrl: 'http://127.0.0.1:1', systemSid: 'A4H'),
      ),
      catalogClientProvider.overrideWithValue(_RunsClient([CatalogSyncRun.fromJson(run)])),
    ],
    child: MaterialApp.router(routerConfig: router),
  ));
  await tester.pumpAndSettle();
}

void main() {
  testWidgets('a run shows how many objects were unchanged', (tester) async {
    await _show(tester, {..._run, 'unchanged': 250});
    expect(find.text('+3 ~1 =250 -0'), findsOneWidget);
  });

  testWidgets('a run from an older server shows 0 unchanged', (tester) async {
    await _show(tester, _run);
    expect(find.text('+3 ~1 =0 -0'), findsOneWidget);
  });
}
