import 'package:flutter/material.dart';

import '../../theme/catalog_tokens.dart';
import '../../theme/escurel_tokens.g.dart';

/// Small caps heading of a section, e.g. "USED BY". Sections are separated
/// by [EscurelSpace.sectionGap], not by cards.
class SectionLabel extends StatelessWidget {
  final String text;

  /// Set when the label sits on the sidebar background.
  final bool onSidebar;

  const SectionLabel(this.text, {super.key, this.onSidebar = false});

  @override
  Widget build(BuildContext context) {
    final p = CatalogTokens.of(context).palette;
    return Text(
      text.toUpperCase(),
      style: EscurelType.sectionLabel
          .copyWith(color: onSidebar ? p.inkSubtleOnSidebar : p.inkSubtle),
    );
  }
}
