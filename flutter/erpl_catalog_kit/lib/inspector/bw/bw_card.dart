import 'package:flutter/material.dart';

import '../../theme/catalog_theme.dart';

/// One titled block of the BW tab.
class BwCard extends StatelessWidget {
  final String title;
  final List<Widget> children;
  const BwCard({super.key, required this.title, required this.children});

  @override
  Widget build(BuildContext context) {
    return Card(
      margin: const EdgeInsets.only(bottom: 12),
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            Text(title, style: Theme.of(context).textTheme.titleMedium),
            const SizedBox(height: 8),
            ...children,
          ],
        ),
      ),
    );
  }
}

class BwSectionTitle extends StatelessWidget {
  final String text;
  const BwSectionTitle(this.text, {super.key});

  @override
  Widget build(BuildContext context) => Padding(
        padding: const EdgeInsets.only(top: 12, bottom: 4),
        child: Text(text, style: Theme.of(context).textTheme.titleSmall),
      );
}

/// A table of technical values that scrolls sideways on a narrow screen.
class BwTable extends StatelessWidget {
  final List<String> columns;
  final List<List<String>> rows;
  const BwTable({super.key, required this.columns, required this.rows});

  @override
  Widget build(BuildContext context) {
    return SingleChildScrollView(
      scrollDirection: Axis.horizontal,
      child: DataTable(
        columnSpacing: 24,
        dataRowMinHeight: 32,
        dataRowMaxHeight: double.infinity,
        headingRowHeight: 36,
        columns: [for (final c in columns) DataColumn(label: Text(c))],
        rows: [
          for (final row in rows)
            DataRow(cells: [
              for (final cell in row)
                DataCell(Text(cell, style: CatalogTheme.monoStyle(context, fontSize: 12))),
            ]),
        ],
      ),
    );
  }
}
