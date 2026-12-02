@EndUserText.label : 'EPM: Product Data Table'
@AbapCatalog.enhancement.category : #EXTENSIBLE_CHARACTER_NUMERIC
@AbapCatalog.tableCategory : #TRANSPARENT
@AbapCatalog.deliveryClass : #L
@AbapCatalog.dataMaintenance : #RESTRICTED
define table snwd_pd {

  @AbapCatalog.foreignKey.label : 'EPM: Client'
  @AbapCatalog.foreignKey.screenCheck : true
  key client      : mandt not null
    with foreign key [0..*,1] t000
      where mandt = snwd_pd.client;
  key node_key    : snwd_node_key not null;
  product_id      : snwd_product_id;
  type_code       : snwd_product_type_code;
  @AbapCatalog.foreignKey.screenCheck : true
  category        : snwd_product_category
    with foreign key [0..*,1] snwd_pd_catgos
      where mandt = snwd_pd.client
        and category = snwd_pd.category
    with value help h_epm_pd_cats
      where category = snwd_pd.category;
  include snwd_admin_data
    extend changed_by :
      remove foreign key
    extend created_by :
      remove foreign key;
  @AbapCatalog.foreignKey.label : 'EPM: Product name'
  @AbapCatalog.foreignKey.screenCheck : true
  name_guid       : snwd_node_key
    with foreign key snwd_text_key
      where client = snwd_pd.client
        and node_key = snwd_pd.name_guid;
  @AbapCatalog.foreignKey.label : 'EPM: Product description'
  @AbapCatalog.foreignKey.screenCheck : true
  desc_guid       : snwd_node_key
    with foreign key snwd_text_key
      where client = snwd_pd.client
        and node_key = snwd_pd.desc_guid;
  @AbapCatalog.foreignKey.label : 'EPM: Business Partner'
  @AbapCatalog.foreignKey.keyType : #KEY
  @AbapCatalog.foreignKey.screenCheck : true
  supplier_guid   : snwd_node_key
    with foreign key [0..*,1] snwd_bpa
      where client = snwd_pd.client
        and node_key = snwd_pd.supplier_guid;
  tax_tarif_code  : snwd_product_tax_tarif_code;
  @AbapCatalog.foreignKey.screenCheck : true
  measure_unit    : snwd_quantity_unit
    with foreign key [0..*,1] t006
      where mandt = snwd_pd.client
        and msehi = snwd_pd.measure_unit
    with value help h_epm_t006
      where msehi = snwd_pd.measure_unit;
  @Semantics.quantity.unitOfMeasure : 'snwd_pd.weight_unit'
  weight_measure  : snwd_weight_measure;
  @AbapCatalog.foreignKey.screenCheck : true
  weight_unit     : snwd_weight_unit
    with foreign key [0..*,1] t006
      where mandt = snwd_pd.client
        and msehi = snwd_pd.weight_unit;
  currency_code   : snwd_curr_code;
  @Semantics.amount.currencyCode : 'snwd_pd.currency_code'
  price           : snwd_unit_price;
  product_pic_url : snwd_product_pic_url;
  @Semantics.quantity.unitOfMeasure : 'snwd_pd.dim_unit'
  width           : snwd_width;
  @Semantics.quantity.unitOfMeasure : 'snwd_pd.dim_unit'
  depth           : snwd_depth;
  @Semantics.quantity.unitOfMeasure : 'snwd_pd.dim_unit'
  height          : snwd_height;
  @AbapCatalog.foreignKey.label : 'EPM: DIm Unit'
  @AbapCatalog.foreignKey.screenCheck : true
  dim_unit        : snwd_dim_unit
    with foreign key [0..*,1] t006
      where mandt = snwd_pd.client
        and msehi = snwd_pd.dim_unit;
  epm_pd_ext      : include incl_eew_snwd_pd;

}