import 'package:flutter/material.dart';

import '../../theme/catalog_tokens.dart';
import '../../theme/escurel_tokens.g.dart';

/// Secondary information: timestamps, counts, identifiers under a title.
class MetaText extends StatelessWidget {
  final String text;

  const MetaText(this.text, {super.key});

  @override
  Widget build(BuildContext context) => Text(
        text,
        style: EscurelType.meta.copyWith(color: CatalogTokens.of(context).palette.inkSubtle),
      );
}
