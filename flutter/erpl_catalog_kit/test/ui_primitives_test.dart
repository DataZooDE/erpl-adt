import 'package:erpl_catalog_kit/theme/escurel_tokens.g.dart';
import 'package:erpl_catalog_kit/widgets/ui/divided_table.dart';
import 'package:erpl_catalog_kit/widgets/ui/kv_table.dart';
import 'package:erpl_catalog_kit/widgets/ui/meta_text.dart';
import 'package:erpl_catalog_kit/widgets/ui/page_header.dart';
import 'package:erpl_catalog_kit/widgets/ui/relative_time.dart';
import 'package:erpl_catalog_kit/widgets/ui/section_label.dart';
import 'package:erpl_catalog_kit/widgets/ui/status_pill.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

/// Deliberately no CatalogTheme: primitives must work in a bare MaterialApp.
Future<void> _show(WidgetTester tester, Widget child) =>
    tester.pumpWidget(MaterialApp(home: Scaffold(body: child)));

BoxDecoration _decoration(WidgetTester tester, Finder finder) =>
    tester.widget<Container>(finder).decoration! as BoxDecoration;

void main() {
  const p = EscurelPalette.light;

  group('StatusPill', () {
    testWidgets('renders a dot and the label on a soft bordered fill', (tester) async {
      await _show(tester, const StatusPill(kind: StatusKind.warning, label: 'Incomplete'));

      expect(find.text('Incomplete'), findsOneWidget);
      expect(_decoration(tester, find.byKey(StatusPill.dotKey)).color, p.warningDot);
      final fill = _decoration(tester, find.byKey(StatusPill.fillKey));
      expect(fill.color, p.warningSoft);
      expect((fill.border! as Border).top.color, p.warningBorder);
      expect((fill.border! as Border).top.width, 1);
    });

    testWidgets('each kind has its own dot colour', (tester) async {
      final dots = <Color?>{};
      for (final kind in StatusKind.values) {
        await _show(tester, StatusPill(kind: kind, label: kind.name));
        dots.add(_decoration(tester, find.byKey(StatusPill.dotKey)).color);
      }
      expect(dots.length, StatusKind.values.length);
    });
  });

  testWidgets('SectionLabel is upper case', (tester) async {
    await _show(tester, const SectionLabel('Used by'));
    expect(find.text('USED BY'), findsOneWidget);
  });

  group('DividedTable', () {
    final rows = [
      for (final name in ['ZSDR01', 'ZSDR02', 'ZSDC01'])
        DividedRow(cells: [Text(name), const Text('HCPR')]),
    ];

    testWidgets('draws one row each with a 1px divider between them', (tester) async {
      await _show(tester, DividedTable(rows: rows));

      expect(find.byKey(DividedTable.rowKey(0)), findsOneWidget);
      expect(find.byKey(DividedTable.rowKey(2)), findsOneWidget);
      expect(find.byKey(DividedTable.rowKey(3)), findsNothing);
      final dividers = tester.widgetList<Divider>(find.byType(Divider));
      expect(dividers.length, 2);
      expect(dividers.every((d) => d.thickness == 1 && d.height == 1), isTrue);
    });

    testWidgets('a header adds one divider', (tester) async {
      await _show(tester, DividedTable(header: const ['Name', 'Type'], rows: rows));
      expect(find.text('NAME'), findsOneWidget);
      expect(find.byType(Divider), findsNWidgets(3));
    });

    testWidgets('a row with detail expands and collapses', (tester) async {
      await _show(
        tester,
        const DividedTable(rows: [
          DividedRow(cells: [Text('2 parts not read')], detail: Text('newerFlag')),
        ]),
      );
      expect(find.text('newerFlag'), findsNothing);
      await tester.tap(find.text('2 parts not read'));
      await tester.pumpAndSettle();
      expect(find.text('newerFlag'), findsOneWidget);
      await tester.tap(find.text('2 parts not read'));
      await tester.pumpAndSettle();
      expect(find.text('newerFlag'), findsNothing);
    });

    testWidgets('a tappable row reports the tap', (tester) async {
      var taps = 0;
      await _show(
        tester,
        DividedTable(rows: [DividedRow(cells: const [Text('0CALDAY')], onTap: () => taps++)]),
      );
      await tester.tap(find.text('0CALDAY'));
      expect(taps, 1);
    });

    testWidgets('shows the empty text when there are no rows', (tester) async {
      await _show(tester, const DividedTable(rows: [], emptyText: 'Nothing uses this'));
      expect(find.text('Nothing uses this'), findsOneWidget);
    });
  });

  testWidgets('KvTable shows muted keys and primary values', (tester) async {
    await _show(
      tester,
      const KvTable(entries: [
        KvEntry('Data type', value: 'CURR'),
        KvEntry('Unit', child: Text('0CURRENCY')),
      ]),
    );
    expect(tester.widget<Text>(find.text('Data type')).style!.color, p.inkMuted);
    expect(tester.widget<Text>(find.text('CURR')).style!.color, p.ink);
    expect(find.text('0CURRENCY'), findsOneWidget);
  });

  testWidgets('PageHeader shows title, subtitle, pill and actions', (tester) async {
    await _show(
      tester,
      PageHeader(
        title: 'Price per Unit',
        subtitle: 'BW · IOBJ · 0D_FC_PRICE',
        pill: const StatusPill(kind: StatusKind.success, label: 'Curated'),
        actions: [TextButton(onPressed: () {}, child: const Text('Curate'))],
      ),
    );
    for (final t in ['Price per Unit', 'BW · IOBJ · 0D_FC_PRICE', 'Curated', 'Curate']) {
      expect(find.text(t), findsOneWidget);
    }
    expect(tester.widget<Text>(find.text('Price per Unit')).style!.fontSize, 16);
  });

  testWidgets('PageHeader of an entity uses the larger title', (tester) async {
    await _show(tester, const PageHeader(title: 'ZSDC01', entity: true));
    final style = tester.widget<Text>(find.text('ZSDC01')).style!;
    expect((style.fontSize, style.fontWeight), (18, FontWeight.w700));
  });

  testWidgets('MetaText is small and subtle', (tester) async {
    await _show(tester, const MetaText('extracted today'));
    final style = tester.widget<Text>(find.text('extracted today')).style!;
    expect((style.fontSize, style.color), (11, p.inkSubtle));
  });

  test('formatRelative counts calendar days', () {
    final now = DateTime(2026, 12, 24, 9);
    final table = {
      DateTime(2026, 12, 24, 0, 5): 'today',
      DateTime(2026, 12, 24, 11): 'today',
      DateTime(2026, 12, 23, 23, 59): 'yesterday',
      DateTime(2026, 12, 22, 12): '2 days ago',
      DateTime(2026, 12, 21): '3 days ago',
      DateTime(2026, 12, 17): '7 days ago',
      DateTime(2026, 12, 16): '2026-12-16',
      DateTime(2025, 1, 5): '2025-01-05',
      DateTime(2026, 12, 26): '2026-12-26',
    };
    for (final e in table.entries) {
      expect(formatRelative(e.key, now), e.value, reason: '${e.key}');
    }
  });
}
