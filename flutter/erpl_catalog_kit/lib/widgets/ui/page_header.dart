import 'package:flutter/material.dart';

import '../../theme/catalog_tokens.dart';
import '../../theme/escurel_tokens.g.dart';
import 'meta_text.dart';

/// Title, optional subtitle, status pill and actions at the top of a page.
class PageHeader extends StatelessWidget {
  final String title;
  final String? subtitle;
  final Widget? pill;
  final List<Widget> actions;

  /// An entity page uses the larger title.
  final bool entity;

  const PageHeader({
    super.key,
    required this.title,
    this.subtitle,
    this.pill,
    this.actions = const [],
    this.entity = false,
  });

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    final style = entity ? EscurelType.entityTitle : EscurelType.pageTitle;
    return Row(
      crossAxisAlignment: CrossAxisAlignment.start,
      children: [
        Expanded(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            mainAxisSize: MainAxisSize.min,
            children: [
              Wrap(
                spacing: EscurelSpace.sm,
                runSpacing: EscurelSpace.xxs,
                crossAxisAlignment: WrapCrossAlignment.center,
                children: [
                  Text(title, style: style.copyWith(color: p.ink)),
                  ?pill,
                ],
              ),
              if (subtitle != null)
                Padding(
                  padding: const EdgeInsets.only(top: 2),
                  child: MetaText(subtitle!),
                ),
            ],
          ),
        ),
        for (final action in actions)
          Padding(padding: const EdgeInsets.only(left: EscurelSpace.xs), child: action),
      ],
    );
  }
}
