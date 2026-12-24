import 'package:flutter/material.dart';
import 'package:google_fonts/google_fonts.dart';

import 'catalog_tokens.dart';
import 'escurel_tokens.g.dart';

/// Light/dark theme for erpl_catalog_kit, built from the Escurel tokens in
/// `design/tokens.json`. A monospace font marks technical identifiers
/// (entity IDs, object types, technical_name) per ux-spec.md §4.
///
/// Fonts stay Inter/JetBrains Mono: Flutter web cannot use the system font
/// stacks that the CSS output of the tokens uses.
class CatalogTheme {
  static TextStyle monoStyle(BuildContext context, {double? fontSize, FontWeight? fontWeight}) {
    return GoogleFonts.jetBrainsMono(
      fontSize: fontSize ?? EscurelType.mono.fontSize,
      fontWeight: fontWeight ?? EscurelType.mono.fontWeight,
      color: Theme.of(context).colorScheme.onSurfaceVariant,
    );
  }

  static ThemeData light() => _theme(Brightness.light, EscurelPalette.light);

  static ThemeData dark() => _theme(Brightness.dark, EscurelPalette.dark);

  static ThemeData _theme(Brightness brightness, EscurelPalette p) {
    // One accent. Material's secondary and tertiary roles are neutral.
    final scheme = ColorScheme(
      brightness: brightness,
      primary: p.primary,
      onPrimary: p.onPrimary,
      primaryContainer: p.primarySoft,
      onPrimaryContainer: p.primary,
      secondary: p.inkMuted,
      onSecondary: p.canvas,
      secondaryContainer: p.neutralSoft,
      onSecondaryContainer: p.ink,
      tertiary: p.inkMuted,
      onTertiary: p.canvas,
      tertiaryContainer: p.neutralSoft,
      onTertiaryContainer: p.ink,
      surface: p.canvas,
      onSurface: p.ink,
      surfaceContainerLowest: p.canvas,
      surfaceContainerLow: p.inset,
      surfaceContainer: p.sidebar,
      surfaceContainerHigh: p.neutralSoft,
      surfaceContainerHighest: p.neutralSoft,
      onSurfaceVariant: p.inkMuted,
      outline: p.inkSubtle,
      outlineVariant: p.line,
      error: p.danger,
      onError: p.canvas,
      errorContainer: p.dangerSoft,
      onErrorContainer: p.danger,
      surfaceTint: Colors.transparent,
    );

    TextStyle ink(TextStyle s) => s.copyWith(color: p.ink);
    final text = TextTheme(
      headlineSmall: ink(EscurelType.entityTitle),
      titleLarge: ink(EscurelType.pageTitle),
      titleMedium: ink(EscurelType.body.copyWith(fontSize: 14, fontWeight: FontWeight.w600)),
      titleSmall: ink(EscurelType.body.copyWith(fontWeight: FontWeight.w600)),
      bodyLarge: ink(EscurelType.body),
      bodyMedium: ink(EscurelType.body),
      bodySmall: EscurelType.meta.copyWith(color: p.inkSubtle),
      labelLarge: ink(EscurelType.body.copyWith(fontWeight: FontWeight.w500)),
      labelMedium: ink(EscurelType.meta.copyWith(fontWeight: FontWeight.w500)),
      labelSmall: EscurelType.sectionLabel.copyWith(color: p.inkSubtle),
    );

    const radius = BorderRadius.all(Radius.circular(EscurelRadius.sm));
    const buttonShape = RoundedRectangleBorder(borderRadius: radius);
    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      textTheme: GoogleFonts.interTextTheme(text),
      scaffoldBackgroundColor: p.canvas,
      visualDensity: VisualDensity.compact,
      dividerTheme: DividerThemeData(color: p.line, thickness: 1, space: 1),
      appBarTheme: AppBarTheme(
        backgroundColor: p.canvas,
        foregroundColor: p.ink,
        elevation: 0,
        scrolledUnderElevation: 0,
      ),
      cardTheme: CardThemeData(
        color: p.canvas,
        elevation: 0,
        shape: RoundedRectangleBorder(
          borderRadius: const BorderRadius.all(Radius.circular(EscurelRadius.md)),
          side: BorderSide(color: p.line),
        ),
      ),
      inputDecorationTheme: InputDecorationTheme(
        isDense: true,
        border: OutlineInputBorder(
          borderRadius: radius,
          borderSide: BorderSide(color: p.lineStrong),
        ),
        enabledBorder: OutlineInputBorder(
          borderRadius: radius,
          borderSide: BorderSide(color: p.lineStrong),
        ),
      ),
      filledButtonTheme: FilledButtonThemeData(
        style: FilledButton.styleFrom(shape: buttonShape),
      ),
      outlinedButtonTheme: OutlinedButtonThemeData(
        style: OutlinedButton.styleFrom(
          shape: buttonShape,
          side: BorderSide(color: p.lineStrong),
        ),
      ),
      extensions: [CatalogTokens(p)],
    );
  }
}

/// Confidentiality → color mapping shared by ConfidentialityBadge and any
/// other widget that needs to signal sensitivity at a glance.
Color confidentialityColor(String? level, BuildContext context) {
  final tokens = CatalogTokens.of(context);
  switch (level) {
    case 'Confidential':
      return tokens.palette.danger;
    case 'Internal':
      return tokens.warning;
    case 'Public':
      return tokens.success;
    default:
      return tokens.palette.inkSubtle;
  }
}

/// Domain → color mapping used by TypeIcon/EntityChip. Neutral for every
/// domain: the chip's label already names it.
Color domainColor(String domain, BuildContext context) =>
    CatalogTokens.of(context).domainColor(domain);
