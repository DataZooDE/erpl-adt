import 'package:flutter/material.dart';

import '../../theme/catalog_tokens.dart';
import '../../theme/escurel_tokens.g.dart';
import 'section_label.dart';

/// One row of a [DividedTable]. A row with a [detail] expands on tap;
/// otherwise a tap calls [onTap].
@immutable
class DividedRow {
  final List<Widget> cells;
  final Widget? detail;
  final VoidCallback? onTap;

  /// Identifies the row across rebuilds, so an open detail stays with its
  /// data when the rows are filtered or re-sorted.
  final Object? id;

  const DividedRow({required this.cells, this.detail, this.onTap, this.id});
}

/// A dense table with 1px dividers and no card around it.
class DividedTable extends StatelessWidget {
  static Key rowKey(int index) => ValueKey('divided-row-$index');

  final List<String>? header;
  final List<DividedRow> rows;

  /// Relative column widths; equal when omitted.
  final List<int>? flex;
  final String? emptyText;

  const DividedTable({super.key, required this.rows, this.header, this.flex, this.emptyText});

  int _flexOf(int column) => flex != null && column < flex!.length ? flex![column] : 1;

  Widget _cells(List<Widget> cells) => Row(
        children: [
          for (var i = 0; i < cells.length; i++)
            Expanded(
              flex: _flexOf(i),
              child: Padding(
                padding: const EdgeInsets.only(right: EscurelSpace.sm),
                child: Align(alignment: Alignment.centerLeft, child: cells[i]),
              ),
            ),
        ],
      );

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    final divider = Divider(height: 1, thickness: 1, color: p.line);
    // Keeps the header aligned when some rows carry an expand chevron.
    final expandable = rows.any((r) => r.detail != null);

    if (rows.isEmpty && header == null) {
      return emptyText == null ? const SizedBox.shrink() : _Empty(emptyText!);
    }
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      mainAxisSize: MainAxisSize.min,
      children: [
        if (header != null) ...[
          Padding(
            padding: EdgeInsets.only(
                left: expandable ? _Row.chevronWidth : 0, bottom: EscurelSpace.xxs),
            child: _cells([for (final h in header!) SectionLabel(h)]),
          ),
          divider,
        ],
        if (rows.isEmpty && emptyText != null) _Empty(emptyText!),
        for (var i = 0; i < rows.length; i++) ...[
          if (i > 0) divider,
          _Row(
            key: rows[i].id == null ? rowKey(i) : ValueKey(rows[i].id),
            row: rows[i],
            content: _cells(rows[i].cells),
            indent: expandable,
          ),
        ],
      ],
    );
  }
}

class _Empty extends StatelessWidget {
  final String text;
  const _Empty(this.text);

  @override
  Widget build(BuildContext context) => Padding(
        padding: const EdgeInsets.symmetric(vertical: EscurelSpace.xs),
        child: Text(
          text,
          style: EscurelType.body.copyWith(color: CatalogTokens.of(context).palette.inkSubtle),
        ),
      );
}

class _Row extends StatefulWidget {
  static const chevronWidth = 20.0;

  final DividedRow row;
  final Widget content;
  final bool indent;

  const _Row({super.key, required this.row, required this.content, required this.indent});

  @override
  State<_Row> createState() => _RowState();
}

class _RowState extends State<_Row> {
  bool _open = false;

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    final detail = widget.row.detail;
    final onTap = detail != null ? () => setState(() => _open = !_open) : widget.row.onTap;

    Widget line = ConstrainedBox(
      constraints: const BoxConstraints(minHeight: 30),
      child: Padding(
        padding: const EdgeInsets.symmetric(vertical: 5),
        child: Row(
          children: [
            if (widget.indent)
              SizedBox(
                width: _Row.chevronWidth,
                child: detail == null
                    ? null
                    : Icon(_open ? Icons.expand_more : Icons.chevron_right,
                        size: 16, color: p.inkSubtle),
              ),
            Expanded(child: widget.content),
          ],
        ),
      ),
    );
    if (onTap != null) {
      line = Material(
        type: MaterialType.transparency,
        child: InkWell(onTap: onTap, hoverColor: p.inset, child: line),
      );
    }
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      children: [
        line,
        if (_open && detail != null)
          Container(
            color: p.inset,
            padding: const EdgeInsets.fromLTRB(
                _Row.chevronWidth, EscurelSpace.xs, EscurelSpace.sm, EscurelSpace.xs),
            child: detail,
          ),
      ],
    );
  }
}
