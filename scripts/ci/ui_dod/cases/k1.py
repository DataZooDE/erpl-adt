from dod_case import Case

CASES = [
    Case("k1_models",
         calls=[("catalog_search", {"query": "0D_FC_PRICE"}),
                ("catalog_get", {"id": "$id:ZT133E1"}),
                ("catalog_get", {"id": "$id:0D_FC_PRICE"}),
                ("catalog_object_types", {}),
                ("catalog_object_subtypes", {}),
                ("catalog_driver_tree", {"id": "$id:0D_FC_PRICE"})],
         queries=[("entity", "k1_entity", {"name": "ZT133E1"}),
                  ("fields", "k1_fields", {"name": "ZT133E1"}),
                  ("iobj", "k1_iobj", {"name": "0D_FC_PRICE"}),
                  ("types", "k1_types", {}),
                  ("subtypes", "k1_subtypes", {}),
                  ("drivers", "k1_drivers", {"name": "0D_FC_PRICE"})],
         ids={"price_id": "0D_FC_PRICE", "adso_id": "ZT133E1"}),
]
