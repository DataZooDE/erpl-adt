import 'package:flutter_riverpod/flutter_riverpod.dart';

import '../client/catalog_models.dart';
import 'catalog_providers.dart';

/// USED BY. Read far beyond the rows the rail shows, for "Show all N".
final railUsedByProvider = FutureProvider.family<List<CatalogEdgeRef>, String>(
    (ref, id) => ref.watch(catalogClientProvider).whereUsed(id, maxResults: 500));

/// DEPENDS ON: outgoing edges. Empty, because no catalog_* tool returns all of
/// them yet (catalog_lineage follows data flow only) and CatalogClient has no
/// call for it.
final railDependsOnProvider = FutureProvider.family<List<CatalogEdgeRef>, String>(
    (ref, id) async => const []);

/// DOWNSTREAM, up to three hops.
final railDownstreamProvider = FutureProvider.family<List<CatalogEdgeRef>, String>(
    (ref, id) => ref.watch(catalogClientProvider).lineage(id, maxDepth: 3));

/// DRIVERS.
final railDriversProvider = FutureProvider.family<List<DriverTreeField>, String>(
    (ref, id) => ref.watch(catalogClientProvider).driverTree(id));
