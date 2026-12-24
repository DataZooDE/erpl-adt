/// erpl_catalog_kit — Flutter catalog explorer for erpl-adt.
///
/// Search, browse, inspect, curate, and monitor the sync status of an
/// erpl-adt catalog cache, talking to the erpl-adt MCP-over-HTTP transport
/// (`erpl-adt mcp --http`). Mirrors escurel_explorer_kit's package shape:
/// a Riverpod/go_router/dio Flutter package, embeddable in a host app or
/// runnable standalone (see example/).
library;

export 'client/catalog_bw_models.dart';
export 'client/catalog_client.dart';
export 'client/catalog_models.dart';
export 'client/mcp_http_catalog_client.dart';
export 'config/catalog_config.dart';
export 'inspector/bw/bw_section.dart';
export 'inspector/entity_page.dart';
export 'inspector/entity_rail.dart';
export 'screens/discover_layout.dart';
export 'shell/app_shell.dart';
export 'shell/catalog_sidebar.dart';
export 'state/catalog_providers.dart';
export 'state/clock.dart';
export 'state/discover_providers.dart';
export 'state/rail_providers.dart';
export 'state/shell_providers.dart';
export 'theme/catalog_theme.dart';
export 'theme/catalog_tokens.dart';
export 'theme/escurel_tokens.g.dart';
export 'widgets/ui/divided_table.dart';
export 'widgets/ui/kv_table.dart';
export 'widgets/ui/meta_text.dart';
export 'widgets/ui/page_header.dart';
export 'widgets/ui/relative_time.dart';
export 'widgets/ui/section_label.dart';
export 'widgets/ui/status_pill.dart';
