/// Read-only views of the `bw` block of `catalog_get` (erpl-adt
/// src/adt/catalog_bw.cpp, CatalogBwToJson: one key per bw_* table).
///
/// The readers behind it grow, so every view is tolerant: unknown keys are
/// ignored and a missing or unexpected value is null (or an empty list).
library;

/// [value] as text; null when missing, empty or not a scalar.
String? bwText(Object? value) {
  if (value is String) return value.isEmpty ? null : value;
  if (value is num || value is bool) return '$value';
  return null;
}

int? bwInt(Object? value) => value is num ? value.toInt() : null;

bool? bwBool(Object? value) => value is bool ? value : null;

Map<String, dynamic>? bwMap(Object? value) => value is Map<String, dynamic> ? value : null;

List<Map<String, dynamic>> bwRows(Object? value) =>
    value is List ? value.whereType<Map<String, dynamic>>().toList() : const [];

List<String> bwStrings(Object? value) =>
    value is List ? [for (final v in value) if (bwText(v) != null) bwText(v)!] : const [];

class BwDetails {
  /// The block as the server sent it.
  final Map<String, dynamic> raw;
  final BwInfoObjectInfo? infoObject;
  final BwAdsoSettings? adso;
  final BwHcprInfo? hcpr;
  final BwTrfnInfo? trfn;

  /// False when the definition has parts this erpl-adt version does not know.
  final bool schemaComplete;
  final List<String> unknownParts;

  /// The number of unknown parts; may exceed the paths listed.
  final int unknownPartsTotal;

  const BwDetails({
    required this.raw,
    this.infoObject,
    this.adso,
    this.hcpr,
    this.trfn,
    this.schemaComplete = true,
    this.unknownParts = const [],
    this.unknownPartsTotal = 0,
  });

  factory BwDetails.fromJson(Map<String, dynamic> j) {
    final unknown = bwStrings(j['unknown_parts']);
    return BwDetails(
      raw: j,
      infoObject: BwInfoObjectInfo.fromBw(j),
      adso: BwAdsoSettings.fromBw(j),
      hcpr: BwHcprInfo.fromBw(j),
      trfn: BwTrfnInfo.fromBw(j),
      schemaComplete: bwBool(j['schema_complete']) ?? true,
      unknownParts: unknown,
      unknownPartsTotal: bwInt(j['unknown_parts_total']) ?? unknown.length,
    );
  }
}

class BwStockCoverage {
  final int? periods;
  final String? calculationType;
  final String? stockKeyfigure;
  final String? demandKeyfigure;
  final String? timeGranularity;

  BwStockCoverage.fromJson(Map<String, dynamic> j)
      : periods = bwInt(j['periods']),
        calculationType = bwText(j['calculation_type']),
        stockKeyfigure = bwText(j['stock_keyfigure']),
        demandKeyfigure = bwText(j['demand_keyfigure']),
        timeGranularity = bwText(j['time_granularity']);
}

class BwAttribute {
  final String name;
  final String? type;
  final bool? timeDependent;
  final String? navName;

  BwAttribute.fromJson(Map<String, dynamic> j)
      : name = bwText(j['attribute_iobj']) ?? '',
        type = bwText(j['attr_type']),
        timeDependent = bwBool(j['time_dependent']),
        navName = bwText(j['nav_name']);
}

class BwInfoObjectInfo {
  final String? iobjType;
  final String? aggregation;
  final String? exceptionAggregation;
  final String? exceptionRefIobj;
  final String? unitIobj;
  final String? fixedUnit;
  final String? fixedCurrency;
  final int? decimals;
  final String? inventoryType;
  final String? inflowIobj;
  final String? outflowIobj;
  final String? valueChangeIobj;
  final BwStockCoverage? stockCoverage;
  final bool? hasMasterData;
  final bool? hasTexts;
  final bool? textsLanguageDependent;
  final bool? textsTimeDependent;
  final bool? hasHierarchies;
  final String? hierarchyTimeDependency;
  final List<String> compounding;
  final List<BwAttribute> attributes;

  BwInfoObjectInfo._(Map<String, dynamic> j, this.compounding, this.attributes)
      : iobjType = bwText(j['iobj_type']),
        aggregation = bwText(j['aggregation']),
        exceptionAggregation = bwText(j['exception_aggregation']),
        exceptionRefIobj = bwText(j['exception_ref_iobj']),
        unitIobj = bwText(j['unit_iobj']),
        fixedUnit = bwText(j['fixed_unit']),
        fixedCurrency = bwText(j['fixed_currency']),
        decimals = bwInt(j['decimals']),
        inventoryType = bwText(j['inventory_type']),
        inflowIobj = bwText(j['inflow_iobj']),
        outflowIobj = bwText(j['outflow_iobj']),
        valueChangeIobj = bwText(j['value_change_iobj']),
        stockCoverage = bwMap(j['stock_coverage']) == null
            ? null
            : BwStockCoverage.fromJson(bwMap(j['stock_coverage'])!),
        hasMasterData = bwBool(j['has_master_data']),
        hasTexts = bwBool(j['has_texts']),
        textsLanguageDependent = bwBool(j['texts_language_dependent']),
        textsTimeDependent = bwBool(j['texts_time_dependent']),
        hasHierarchies = bwBool(j['has_hierarchies']),
        hierarchyTimeDependency = bwText(bwMap(j['hierarchy_props'])?['time_dependency']);

  static BwInfoObjectInfo? fromBw(Map<String, dynamic> bw) {
    final row = bwMap(bw['infoobject']);
    if (row == null) return null;
    return BwInfoObjectInfo._(
      row,
      [
        for (final r in bwRows(bw['iobj_compounding']))
          if (bwText(r['compound_iobj']) != null) bwText(r['compound_iobj'])!,
      ],
      [for (final r in bwRows(bw['iobj_attributes'])) BwAttribute.fromJson(r)],
    );
  }

  bool get isKeyFigure => iobjType == 'KYF';

  /// Inventory types 1 and 2 are the non-cumulative key figures.
  bool get isNonCumulative => inventoryType == '1' || inventoryType == '2';
}

class BwAdsoSettings {
  final String? modelType;

  /// Label/value pairs: the flags first, then what else the definition says.
  final List<MapEntry<String, String>> rows;

  const BwAdsoSettings({this.modelType, this.rows = const []});

  static const _flags = {
    'activate_data': ('Activate data', 'activateData'),
    'write_changelog': ('Write change log', 'writeChangelog'),
    'unique_records': ('Unique data records', 'uniqueDataRecords'),
    'direct_update': ('Direct update', 'directUpdate'),
    'planning_mode': ('Planning mode', 'planningMode'),
    'is_ncum': ('Non-cumulative key figures', 'isNcum'),
    'snapshot': ('Snapshot scenario', 'snapShotScenario'),
    'cube_delta_only': ('Cube delta only', 'cubeDeltaOnly'),
  };

  static BwAdsoSettings? fromBw(Map<String, dynamic> bw) {
    final row = bwMap(bw['adso_settings']);
    if (row == null) return null;
    final shown = {'ncumtim', for (final flag in _flags.values) flag.$2};
    final ncumTime = bwText(row['ncum_time']);
    return BwAdsoSettings(
      modelType: bwText(row['model_type']),
      rows: [
        for (final flag in _flags.entries)
          if (bwBool(row[flag.key]) != null)
            MapEntry(flag.value.$1, row[flag.key] == true ? 'Yes' : 'No'),
        if (ncumTime != null) MapEntry('Non-cumulative time characteristic', ncumTime),
        for (final other in (bwMap(row['settings']) ?? const <String, dynamic>{}).entries)
          if (!shown.contains(other.key) && bwText(other.value) != null)
            MapEntry(other.key, bwText(other.value)!),
      ],
    );
  }
}

class BwJoin {
  final List<String> leftFields;
  final List<String> rightFields;

  /// Every other scalar the join states (type, cardinality, inputs).
  final Map<String, String> properties;

  BwJoin.fromJson(Map<String, dynamic> j)
      : leftFields = bwStrings(j['left_fields']),
        rightFields = bwStrings(j['right_fields']),
        properties = {
          for (final e in j.entries)
            if (bwText(e.value) != null) e.key: bwText(e.value)!,
        };
}

class BwHcprNode {
  final String name;
  final String? type;
  final bool isDefault;
  final List<BwJoin> joins;

  BwHcprNode.fromJson(Map<String, dynamic> j)
      : name = bwText(j['node']) ?? '',
        type = bwText(j['node_type']),
        isDefault = bwBool(j['is_default']) ?? false,
        joins = [for (final r in bwRows(j['joins'])) BwJoin.fromJson(r)];
}

class BwHcprInput {
  final String node;
  final String input;
  final String? alias;
  final String? provider;
  final String? providerType;

  BwHcprInput.fromJson(Map<String, dynamic> j)
      : node = bwText(j['node']) ?? '',
        input = bwText(j['input']) ?? '',
        alias = bwText(j['alias']),
        provider = bwText(j['provider']),
        providerType = bwText(j['provider_type']);
}

class BwHcprMapping {
  final String node;
  final String input;
  final String target;
  final String? source;
  final String? constant;
  final bool isNull;

  BwHcprMapping.fromJson(Map<String, dynamic> j)
      : node = bwText(j['node']) ?? '',
        input = bwText(j['input']) ?? '',
        target = bwText(j['target_field']) ?? '',
        source = bwText(j['source_field']),
        // An empty constant is a constant, too.
        constant = j['constant'] is String ? j['constant'] as String : null,
        isNull = bwBool(j['is_null']) ?? false;
}

class BwHcprInfo {
  final List<BwHcprNode> nodes;
  final List<BwHcprInput> inputs;
  final List<BwHcprMapping> mappings;

  const BwHcprInfo({this.nodes = const [], this.inputs = const [], this.mappings = const []});

  static BwHcprInfo? fromBw(Map<String, dynamic> bw) {
    const keys = ['hcpr_settings', 'hcpr_nodes', 'hcpr_inputs', 'hcpr_mappings'];
    if (!keys.any(bw.containsKey)) return null;
    return BwHcprInfo(
      nodes: [for (final r in bwRows(bw['hcpr_nodes'])) BwHcprNode.fromJson(r)],
      inputs: [for (final r in bwRows(bw['hcpr_inputs'])) BwHcprInput.fromJson(r)],
      mappings: [for (final r in bwRows(bw['hcpr_mappings'])) BwHcprMapping.fromJson(r)],
    );
  }
}

class BwTrfnRule {
  final String? ruleId;
  final String? groupId;
  final String? ruleType;
  final String? kind;
  final List<String> sourceFields;
  final List<String> targetFields;
  final String? formula;
  final String? constant;
  final String? lookupObject;
  final String? lookupType;
  final String? routineClass;
  final String? routineMethod;

  BwTrfnRule.fromJson(Map<String, dynamic> j)
      : ruleId = bwText(j['rule_id']),
        groupId = bwText(j['group_id']),
        ruleType = bwText(j['rule_type']),
        kind = bwText(j['kind']),
        sourceFields = bwStrings(j['source_fields']),
        targetFields = bwStrings(j['target_fields']),
        formula = bwText(j['formula']),
        constant = bwText(j['constant']),
        lookupObject = bwText(j['lookup_object']),
        lookupType = bwText(j['lookup_type']),
        routineClass = bwText(j['routine_class']),
        routineMethod = bwText(j['routine_method']);
}

class BwTrfnRoutine {
  final String? kind;
  final String? className;
  final String? method;
  final String? field;

  /// The ABAP source, when the sync read it.
  final String? source;

  BwTrfnRoutine.fromJson(Map<String, dynamic> j)
      : kind = bwText(j['kind']),
        className = bwText(j['class_name']),
        method = bwText(j['method']),
        field = bwText(j['field']),
        source = bwText(j['abap_source']);
}

class BwTrfnInfo {
  final String? sourceName;
  final String? sourceType;
  final String? targetName;
  final String? targetType;
  final List<BwTrfnRule> rules;
  final List<BwTrfnRoutine> routines;

  const BwTrfnInfo({
    this.sourceName,
    this.sourceType,
    this.targetName,
    this.targetType,
    this.rules = const [],
    this.routines = const [],
  });

  static BwTrfnInfo? fromBw(Map<String, dynamic> bw) {
    const keys = ['trfn_settings', 'trfn_rules', 'trfn_routines'];
    if (!keys.any(bw.containsKey)) return null;
    final settings = bwMap(bw['trfn_settings']);
    return BwTrfnInfo(
      sourceName: bwText(settings?['source_name']),
      sourceType: bwText(settings?['source_type']),
      targetName: bwText(settings?['target_name']),
      targetType: bwText(settings?['target_type']),
      rules: [for (final r in bwRows(bw['trfn_rules'])) BwTrfnRule.fromJson(r)],
      routines: [for (final r in bwRows(bw['trfn_routines'])) BwTrfnRoutine.fromJson(r)],
    );
  }
}
