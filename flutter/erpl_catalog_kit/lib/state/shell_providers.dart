import 'package:flutter_riverpod/flutter_riverpod.dart';

import '../client/catalog_models.dart';
import 'catalog_providers.dart';
import 'discover_providers.dart';

/// The domains the sidebar lists, in its order.
const catalogDomains = ['ABAP', 'DDIC', 'CDS', 'BW'];

/// Entities per domain; every one of [catalogDomains] has an entry.
final domainCountsProvider = FutureProvider<Map<String, int>>((ref) async {
  final types = await ref.watch(typeTreeProvider.future);
  final counts = {for (final domain in catalogDomains) domain: 0};
  for (final type in types) {
    counts.update(type.domain, (n) => n + type.count, ifAbsent: () => type.count);
  }
  return counts;
});

/// The newest sync run; null before the first one.
final latestSyncRunProvider = FutureProvider<CatalogSyncRun?>((ref) async {
  final runs = await ref.watch(syncStatusProvider.future);
  return runs.isEmpty ? null : runs.first;
});
