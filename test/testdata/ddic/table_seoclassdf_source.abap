@EndUserText.label : 'Definition Klasse/Interface'
@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE
@AbapCatalog.tableCategory : #TRANSPARENT
@AbapCatalog.deliveryClass : #W
@AbapCatalog.dataMaintenance : #RESTRICTED
define table seoclassdf {

  key include seoclskey not null;
  key version     : seoversion not null;
  category        : seocategry;
  exposure        : seoexpose;
  state           : seostate;
  release         : seorelstat;
  include seochange;
  chgdanyby       : unam;
  chgdanyon       : rdir_udate;
  include seoclsapx
    extend refclsname :
      remove foreign key;
  include seotrdir;
  clsbcimpl       : seoclsname;
  r3release       : saprelease;
  clsbctrans      : seobctrans;
  clsbccat        : seobccat;
  @EndUserText.label : 'direkt implementierte Business Klasse'
  clsbcnodel      : abap.char(1);
  clsaddon        : seoclsname;
  msg_id          : abp_msgi;
  clsproxy        : seoproxy;
  clssharedmemory : seo_shared_memory_enabled;
  with_unit_tests : seoflag;
  duration_type   : saunit_d_allowed_rt_duration;
  risk_level      : saunit_d_allowed_risk_level;
  within_package  : seopack;

}