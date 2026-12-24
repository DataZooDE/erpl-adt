import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import 'bw_card.dart';

/// Nodes with their joins, the inputs per node, and the field mappings.
class BwHcprCard extends StatefulWidget {
  final BwHcprInfo info;
  const BwHcprCard({super.key, required this.info});

  @override
  State<BwHcprCard> createState() => _BwHcprCardState();
}

class _BwHcprCardState extends State<BwHcprCard> {
  /// Large views have thousands of mappings; a table that long stalls the page.
  static const _maxMappings = 200;

  String _filter = '';

  static String _value(BwHcprMapping m) {
    if (m.constant != null) return "constant '${m.constant}'";
    if (m.source != null) return m.source!;
    return m.isNull ? 'null' : '';
  }

  static String _join(BwJoin join) {
    final pairs = [
      for (var i = 0; i < join.leftFields.length || i < join.rightFields.length; i++)
        '${i < join.leftFields.length ? join.leftFields[i] : '?'} = '
            '${i < join.rightFields.length ? join.rightFields[i] : '?'}',
    ].join(', ');
    final traits =
        join.properties.entries.map((e) => '${e.key} ${e.value}').join(' · ');
    return [pairs, traits].where((s) => s.isNotEmpty).join(' · ');
  }

  /// The nodes the view states, plus any an input names without one.
  List<BwHcprNode> get _nodes {
    final nodes = [...widget.info.nodes];
    final known = {for (final n in nodes) n.name};
    for (final input in widget.info.inputs) {
      if (known.add(input.node)) nodes.add(BwHcprNode.fromJson({'node': input.node}));
    }
    return nodes;
  }

  @override
  Widget build(BuildContext context) {
    final needle = _filter.trim().toLowerCase();
    final matches = [
      for (final m in widget.info.mappings)
        if (needle.isEmpty ||
            [m.target, _value(m), m.input, m.node]
                .any((s) => s.toLowerCase().contains(needle)))
          m,
    ];
    return BwCard(title: 'CompositeProvider', children: [
      for (final node in _nodes) ...[
        BwSectionTitle(_nodeTitle(node)),
        for (final join in node.joins) Text('Join: ${_join(join)}'),
        if (widget.info.inputs.any((i) => i.node == node.name))
          BwTable(
            columns: const ['Provider', 'Type', 'Alias'],
            rows: [
              for (final i in widget.info.inputs)
                if (i.node == node.name)
                  [i.provider ?? i.input, i.providerType ?? '', i.alias ?? ''],
            ],
          ),
      ],
      if (widget.info.mappings.isNotEmpty) ...[
        BwSectionTitle('Field mappings (${widget.info.mappings.length})'),
        TextField(
          decoration: const InputDecoration(
            hintText: 'Filter by field or input',
            prefixIcon: Icon(Icons.filter_list),
            isDense: true,
          ),
          onChanged: (value) => setState(() => _filter = value),
        ),
        BwTable(
          columns: const ['Target', 'Source', 'Input', 'Node'],
          rows: [
            for (final m in matches.take(_maxMappings))
              [m.target, _value(m), m.input, m.node],
          ],
        ),
        if (matches.length > _maxMappings)
          Text('${matches.length - _maxMappings} more — narrow the filter.'),
      ],
    ]);
  }

  static String _nodeTitle(BwHcprNode node) {
    final traits = [
      if (node.type != null) node.type!,
      if (node.isDefault) 'default',
    ].join(', ');
    return traits.isEmpty ? node.name : '${node.name} ($traits)';
  }
}
