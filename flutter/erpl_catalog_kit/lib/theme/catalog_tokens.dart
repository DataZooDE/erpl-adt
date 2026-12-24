import 'package:flutter/material.dart';

import 'escurel_tokens.g.dart';

/// The Escurel palette as a [ThemeExtension], for the colours Material's
/// [ColorScheme] has no slot for. Spacing, radii and type sizes do not vary
/// with brightness; use the generated `Escurel*` constants for those.
@immutable
class CatalogTokens extends ThemeExtension<CatalogTokens> {
  final EscurelPalette palette;

  const CatalogTokens(this.palette);

  /// The tokens of the current theme. Widgets built under a theme without the
  /// extension (tests, embedding apps) get the palette for its brightness.
  static CatalogTokens of(BuildContext context) {
    final theme = Theme.of(context);
    return theme.extension<CatalogTokens>() ??
        CatalogTokens(theme.brightness == Brightness.dark
            ? EscurelPalette.dark
            : EscurelPalette.light);
  }

  /// Status colours, readable as text.
  Color get success => palette.success;
  Color get warning => palette.warning;
  Color get info => palette.primary;

  /// Domains are told apart by their label, not by colour.
  Color domainColor(String domain) => palette.inkMuted;

  @override
  CatalogTokens copyWith({EscurelPalette? palette}) => CatalogTokens(palette ?? this.palette);

  @override
  CatalogTokens lerp(ThemeExtension<CatalogTokens>? other, double t) =>
      other is CatalogTokens && t >= 0.5 ? other : this;
}
