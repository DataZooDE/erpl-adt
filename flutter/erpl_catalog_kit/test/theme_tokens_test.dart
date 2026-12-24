import 'package:erpl_catalog_kit/theme/catalog_theme.dart';
import 'package:erpl_catalog_kit/theme/catalog_tokens.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  testWidgets('the light theme uses the Escurel palette', (tester) async {
    final theme = CatalogTheme.light();
    final scheme = theme.colorScheme;

    expect(scheme.primary, const Color(0xFF0B5D56));
    expect(scheme.surface, const Color(0xFFFFFFFF));
    expect(theme.scaffoldBackgroundColor, const Color(0xFFFFFFFF));
    expect(scheme.onSurface, const Color(0xFF091D2E));
    expect(scheme.onSurfaceVariant, const Color(0xFF4A6073));
    // No second accent: the mint and the extra teals are gone.
    expect(scheme.secondary, scheme.onSurfaceVariant);
    expect(scheme.tertiary, scheme.onSurfaceVariant);
    expect(scheme.secondaryContainer, const Color(0xFFEDF2F7));
  });

  testWidgets('domains are not colour coded', (tester) async {
    final tokens = CatalogTheme.light().extension<CatalogTokens>()!;
    final colors = {for (final d in ['BW', 'CDS', 'DDIC', 'ABAP']) tokens.domainColor(d)};
    expect(colors, {tokens.palette.inkMuted});
  });

  testWidgets('the dark theme derives from the same accent, not a blue seed', (tester) async {
    final scheme = CatalogTheme.dark().colorScheme;
    expect(scheme.brightness, Brightness.dark);
    final accent = HSLColor.fromColor(scheme.primary).hue;
    final light = HSLColor.fromColor(const Color(0xFF0B5D56)).hue;
    expect((accent - light).abs(), lessThan(4));
  });

  testWidgets('type scale follows the 13px base', (tester) async {
    final text = CatalogTheme.light().textTheme;
    expect(text.bodyMedium!.fontSize, 13);
    expect(text.titleLarge!.fontSize, 16);
    expect(text.titleLarge!.fontWeight, FontWeight.w600);
    expect(text.headlineSmall!.fontSize, 18);
    expect(text.headlineSmall!.fontWeight, FontWeight.w700);
    expect(text.bodySmall!.fontSize, 11);
  });
}
