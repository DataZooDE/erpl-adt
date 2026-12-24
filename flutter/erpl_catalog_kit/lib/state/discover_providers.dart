import 'package:flutter_riverpod/flutter_riverpod.dart';

import '../client/catalog_models.dart';
import 'catalog_providers.dart';

/// Domain -> type counts of the whole catalog. Unlike [objectTypesProvider],
/// typing in the search box does not narrow them.
final typeTreeProvider = FutureProvider<List<CatalogObjectTypeCount>>(
    (ref) => ref.watch(catalogClientProvider).objectTypes());

/// The level below [typeTreeProvider], where a type has subtypes.
final subtypeTreeProvider = FutureProvider<List<CatalogObjectSubtypeCount>>(
    (ref) => ref.watch(catalogClientProvider).objectSubtypes());

/// Open nodes of the type tree: "BW", "BW/HCPR".
final expandedTreeNodesProvider = StateProvider<Set<String>>((_) => const {});
