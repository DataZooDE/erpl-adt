"! Demo data flow for erpl-adt's lineage views, run by create_lineage_flow.py. SAP-internal BW classes without a
"! release contract: verified on the A4H trial (SAP_BW 816) only. Creates what is missing, deletes only what lies in
"! InfoArea ZERPL_LINEAGE. No data is loaded.
CLASS zcl_erpl_lineage_flow DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
  PRIVATE SECTION.
    CONSTANTS: mode       TYPE string VALUE `__MODE__`,
               area       TYPE rsinfoarea VALUE 'ZERPL_LINEAGE',
               logsys     TYPE rsslogsys VALUE 'ZERPL_FILE',
               datasource TYPE roosourcer VALUE 'ZERPL_DS_SALES',
               adso       TYPE rsoadsonm VALUE 'ZERPL_SAL',
               hcpr       TYPE c LENGTH 30 VALUE 'ZERPL_HCPR'.
    DATA out TYPE REF TO if_oo_adt_classrun_out.
    METHODS note IMPORTING line TYPE string.
    METHODS fail IMPORTING line TYPE string.
    METHODS sy_text RETURNING VALUE(result) TYPE string.
    METHODS why IMPORTING error TYPE REF TO cx_root RETURNING VALUE(result) TYPE string.
    METHODS ds_name RETURNING VALUE(result) TYPE sobj_name.
    METHODS create_area.
    METHODS create_source_system.
    METHODS create_adso.
    METHODS create_datasource.
    METHODS create_trfn.
    METHODS create_dtp.
    METHODS create_hcpr.
    METHODS drop.
ENDCLASS.


CLASS zcl_erpl_lineage_flow IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    me->out = out.
    IF mode = `DROP`.
      drop( ).
    ELSE.
      create_area( ).
      create_source_system( ).
      create_adso( ).
      create_datasource( ).
      create_trfn( ).
      create_dtp( ).
      create_hcpr( ).
    ENDIF.
    out->write( `FLOW END` ).
  ENDMETHOD.

  METHOD note.
    out->write( |FLOW OK { line }| ).
  ENDMETHOD.

  METHOD fail.
    out->write( |FLOW FAILED { line }| ).
  ENDMETHOD.

  METHOD sy_text.
    IF sy-msgid IS NOT INITIAL.
      MESSAGE ID sy-msgid TYPE 'S' NUMBER sy-msgno WITH sy-msgv1 sy-msgv2 sy-msgv3 sy-msgv4 INTO result.
    ENDIF.
  ENDMETHOD.

  METHOD why.
    DATA(x) = error.
    WHILE x IS BOUND.
      result = |{ result } { x->get_text( ) }|.
      x = x->previous.
    ENDWHILE.
    result = |{ result } { sy_text( ) }|.
  ENDMETHOD.

  METHOD ds_name.
    " RSTRAN and RSBKDTP name a DataSource by name (30 characters) and source system
    DATA name TYPE c LENGTH 40.
    name(30) = datasource.
    name+30(10) = logsys.
    result = name.
  ENDMETHOD.

  METHOD create_area.
    SELECT SINGLE @abap_true FROM rsdarea WHERE infoarea = @area AND objvers = 'A' INTO @DATA(exists).
    IF exists = abap_true.
      note( |AREA { area } exists| ).
      RETURN.
    ENDIF.
    CALL FUNCTION 'RSAPI_AREA_CREATE'
      EXPORTING i_parentname = CONV rsawbnfoldernm( '' ) i_nodename = CONV rsawbnfoldernm( area )
                i_txtsh = CONV rstxtsh( 'erpl-adt lineage' ) i_txtlg = CONV rstxtlg( 'erpl-adt lineage demo flow' )
      EXCEPTIONS cancelled = 1 OTHERS = 2.
    IF sy-subrc = 0.
      note( |AREA { area } created| ).
    ELSE.
      fail( |AREA { area } { sy_text( ) }| ).
    ENDIF.
  ENDMETHOD.

  METHOD create_source_system.
    SELECT SINGLE @abap_true FROM rsbasidoc WHERE slogsys = @logsys INTO @DATA(exists).
    IF exists = abap_true.
      note( |LSYS { logsys } exists| ).
      RETURN.
    ENDIF.
    DATA name TYPE rsa_logsys.
    DATA stext TYPE tbdlst-stext VALUE 'erpl-adt lineage files'.
    DATA langu TYPE sy-langu.
    name = logsys.
    langu = sy-langu.
    CALL FUNCTION 'RSAR_LOGICAL_SYSTEM_CREATE_NEW'
      EXPORTING i_srctype = CONV rsa_srctype( 'F' ) i_no_dialog = 'X' i_no_transport = 'X'
      CHANGING c_langu = langu c_logsys = name c_stext = stext
      EXCEPTIONS logsys_exists = 1 OTHERS = 2.
    IF sy-subrc <> 0.
      fail( |LSYS { logsys } { sy_text( ) }| ).
      RETURN.
    ENDIF.
    COMMIT WORK AND WAIT.
    note( |LSYS { logsys } created| ).
  ENDMETHOD.

  METHOD create_adso.
    SELECT SINGLE @abap_true FROM rsoadso WHERE adsonm = @adso AND objvers = 'A' INTO @DATA(exists).
    IF exists = abap_true.
      note( |ADSO { adso } exists| ).
      RETURN.
    ENDIF.
    DATA objects TYPE cl_rso_adso_api=>tn_t_object.
    LOOP AT VALUE string_table( ( `0D_NW_SOLD` ) ( `0D_NW_PROD` ) ( `0CALDAY` ) ( `0CURRENCY` ) ( `0D_NW_NETV` ) )
         INTO DATA(field).
      DATA(kyf) = xsdbool( field = `0D_NW_NETV` ).
      APPEND VALUE #( fieldname = field iobjnm = field sid_determination_mode = COND #( WHEN kyf = abap_false THEN 'R' )
                      aggregation = COND #( WHEN kyf = abap_true THEN 'SUM' ) ) TO objects.
    ENDLOOP.
    TRY.
        cl_rso_adso_api=>create(
          EXPORTING i_adsonm = adso i_text = 'erpl-adt demo sales' i_infoarea = area
                    i_s_adsoflags = cl_rso_adso_api=>get_adso_flags_from_model_tmpl( cl_rso_adso_api=>tn_c_model_tmpl-standard )
                    i_t_object = objects i_t_dimension = VALUE #( )
                    i_t_key = VALUE #( ( `0D_NW_SOLD` ) ( `0D_NW_PROD` ) ( `0CALDAY` ) )
          IMPORTING e_t_msg = DATA(msgs) ).
        SELECT SINGLE @abap_true FROM rsoadso WHERE adsonm = @adso AND objvers = 'A' INTO @exists.
        IF exists = abap_true.
          note( |ADSO { adso } created| ).
        ELSE.
          LOOP AT msgs INTO DATA(msg) WHERE msgty CA 'EAX'.
            MESSAGE ID msg-msgid TYPE 'S' NUMBER msg-msgno WITH msg-msgv1 msg-msgv2 msg-msgv3 msg-msgv4 INTO DATA(text).
            fail( |ADSO { adso } { text }| ).
          ENDLOOP.
          fail( |ADSO { adso } not active| ).
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |ADSO { adso } { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.

  METHOD create_datasource.
    SELECT SINGLE @abap_true FROM rsds WHERE datasource = @datasource AND logsys = @logsys AND objvers = 'A'
      AND objstat = 'ACT' INTO @DATA(exists).
    IF exists = abap_true.
      note( |RSDS { datasource } exists| ).
      RETURN.
    ENDIF.
    TRY.
        cl_rsds_rsds=>create_object(
          EXPORTING i_datasource = datasource i_logsys = logsys i_new = 'X' i_type = 'D' i_modify = 'X'
          RECEIVING r_r_datasource = DATA(ds)
          EXCEPTIONS OTHERS = 1 ).
        IF sy-subrc <> 0.
          fail( |RSDS { datasource } not created { sy_text( ) }| ).
          RETURN.
        ENDIF.
        ds->create_nvers_from_tmpl(
          EXPORTING i_datasource = datasource i_logsys = logsys i_type = 'D' i_txtlg = 'erpl-adt demo sales file'
                    i_tlogo_tmpl = 'ADSO' i_subt_tmpl = '' i_objnm_tmpl = CONV #( adso ) i_dark_copy = 'X'
          EXCEPTIONS OTHERS = 1 ).
        IF sy-subrc <> 0.
          fail( |RSDS { datasource } template { sy_text( ) }| ).
          RETURN.
        ENDIF.
        ds->if_rso_tlogo_maintain~save( IMPORTING e_subrc = DATA(saved) ).
        ds->if_rso_tlogo_maintain~activate( IMPORTING e_subrc = DATA(activated) ).
        COMMIT WORK AND WAIT.
        SELECT SINGLE objstat FROM rsds WHERE datasource = @datasource AND logsys = @logsys AND objvers = 'A'
          INTO @DATA(stat).
        IF stat = 'ACT'.
          note( |RSDS { datasource } active| ).
        ELSE.
          fail( |RSDS { datasource } saved { saved } activated { activated } status { stat } { sy_text( ) }| ).
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |RSDS { datasource } { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.

  METHOD create_trfn.
    DATA(source) = ds_name( ).
    SELECT SINGLE tranid FROM rstran
      WHERE objvers = 'A' AND sourcename = @source AND targettype = 'ADSO' AND targetname = @adso INTO @DATA(id).
    IF sy-subrc = 0.
      note( |TRFN { id } exists| ).
      RETURN.
    ENDIF.
    TRY.
        SELECT SINGLE tranid FROM rstran " a failed run leaves an inactive version
          WHERE objvers = 'M' AND sourcename = @source AND targettype = 'ADSO' AND targetname = @adso INTO @id.
        IF sy-subrc = 0.
          cl_rstran_trfn=>factory( i_tranid = id )->if_rso_tlogo_maintain~delete( ).
        ENDIF.
        " SAP proposes the field mapping itself
        DATA(tran) = NEW cl_rstran_maintain( i_s_source = VALUE #( tlogo = 'RSDS' objnm = source )
                                             i_s_target = VALUE #( tlogo = 'ADSO' objnm = adso )
                                             i_mode = rsawc_c_tfc-create i_currunit_allowed = abap_false ).
        tran->get_header_info( IMPORTING e_tran_info = DATA(info) ).
        id = info-tranid.
        tran->execute( EXPORTING i_wrkmode = cl_rstran_stat=>wrkmode_save IMPORTING e_subrc = DATA(saved) ).
        tran->execute( EXPORTING i_wrkmode = cl_rstran_stat=>wrkmode_activate IMPORTING e_subrc = DATA(activated) ).
        SELECT SINGLE objstat FROM rstran WHERE tranid = @id AND objvers = 'A' INTO @DATA(stat).
        SELECT COUNT(*) FROM rstranrule WHERE tranid = @id AND objvers = 'A' INTO @DATA(rules).
        IF stat = 'ACT'.
          note( |TRFN { id } active, { rules } rules| ).
        ELSE.
          fail( |TRFN saved { saved } activated { activated } status { stat } { sy_text( ) }| ).
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |TRFN { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.

  METHOD create_dtp.
    DATA(source) = ds_name( ).
    SELECT SINGLE dtp FROM rsbkdtp WHERE objvers = 'A' AND src = @source AND tgt = @adso INTO @DATA(dtp).
    IF sy-subrc = 0.
      note( |DTP { dtp } exists| ).
      RETURN.
    ENDIF.
    SELECT SINGLE tranid FROM rstran
      WHERE objvers = 'A' AND sourcename = @source AND targettype = 'ADSO' AND targetname = @adso INTO @DATA(tranid).
    IF sy-subrc <> 0.
      fail( `DTP needs an active transformation` ).
      RETURN.
    ENDIF.
    TRY.
        cl_rsbk_dtp=>create_from_tlogo_list(
          i_t_tlogo = VALUE #( ( tlogo = 'RSDS' objnm = source )
                               ( tlogo = 'TRFN' objnm = tranid )
                               ( tlogo = 'ADSO' objnm = adso ) )
          i_dtptype = rsbc_c_dtptype-standard ).
        SELECT SINGLE dtp FROM rsbkdtp WHERE src = @source AND tgt = @adso INTO @dtp.
        SELECT SINGLE @abap_true FROM rsbkdtp WHERE dtp = @dtp AND objvers = 'A' INTO @DATA(active).
        IF active = abap_false.
          DATA(ref) = cl_rsbk_dtp=>factory( dtp ).
          ref->if_rso_tlogo_maintain~save( IMPORTING e_subrc = DATA(saved) ).
          ref->if_rso_tlogo_maintain~activate( IMPORTING e_subrc = DATA(activated) ).
          COMMIT WORK AND WAIT.
        ENDIF.
        SELECT SINGLE @abap_true FROM rsbkdtp WHERE dtp = @dtp AND objvers = 'A' INTO @active.
        IF active = abap_true.
          note( |DTP { dtp } active| ).
        ELSE.
          fail( |DTP { dtp } saved { saved } activated { activated } { sy_text( ) }| ).
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |DTP { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.

  METHOD create_hcpr.
    SELECT SINGLE @abap_true FROM rsohcpr WHERE hcprnm = @hcpr AND objvers = 'A' INTO @DATA(exists).
    IF exists = abap_true.
      note( |HCPR { hcpr } exists| ).
      RETURN.
    ENDIF.
    TRY.
        cl_rso_hcpr_metadata_api=>create_union(
          EXPORTING i_hcprnm = CONV #( hcpr ) i_description = 'erpl-adt demo sales' i_infoarea = area
                    i_t_part_provider = VALUE #( ( CONV #( adso ) ) )
          IMPORTING e_r_msg = DATA(msg) e_success = DATA(ok) ).
        IF ok = abap_true.
          note( |HCPR { hcpr } created| ).
        ELSE.
          LOOP AT msg->get_all_msg( ) INTO DATA(m).
            out->write( |{ m-msgid } { m-msgno } { m-msgv1 } { m-msgv2 }| ).
          ENDLOOP.
          fail( |HCPR { hcpr } not created| ).
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |HCPR { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.

  METHOD drop.
    " Everything hangs on the InfoArea check: objects of the same name elsewhere are not ours
    DATA(source) = ds_name( ).
    DATA subrc TYPE sy-subrc.
    SELECT SINGLE infoarea FROM rsohcpr WHERE hcprnm = @hcpr INTO @DATA(hcpr_area).
    DATA(hcpr_there) = xsdbool( sy-subrc = 0 ).
    SELECT SINGLE infoarea FROM rsoadso WHERE adsonm = @adso INTO @DATA(adso_area).
    DATA(adso_there) = xsdbool( sy-subrc = 0 ).
    IF ( hcpr_there = abap_true AND hcpr_area <> area ) OR ( adso_there = abap_true AND adso_area <> area ).
      fail( `an object of the flow lies in another InfoArea: nothing deleted` ).
      RETURN.
    ENDIF.
    TRY.
        IF hcpr_there = abap_true.
          cl_rso_hcpr_metadata_api=>delete( EXPORTING i_hcprnm = CONV #( hcpr ) i_force_deletion = abap_true ).
          note( |HCPR { hcpr } deleted| ).
        ENDIF.
        SELECT DISTINCT dtp FROM rsbkdtp WHERE src = @source AND tgt = @adso INTO TABLE @DATA(dtps).
        LOOP AT dtps INTO DATA(d).
          cl_rsbk_dtp=>factory( d-dtp )->if_rso_tlogo_maintain~delete( IMPORTING e_subrc = subrc ).
          note( |DTP { d-dtp } deleted, subrc { subrc }| ).
        ENDLOOP.
        SELECT DISTINCT tranid FROM rstran WHERE sourcename = @source AND targetname = @adso INTO TABLE @DATA(trans).
        LOOP AT trans INTO DATA(t).
          cl_rstran_trfn=>factory( i_tranid = t-tranid )->if_rso_tlogo_maintain~delete( IMPORTING e_subrc = subrc ).
          note( |TRFN { t-tranid } deleted, subrc { subrc }| ).
        ENDLOOP.
        SELECT SINGLE @abap_true FROM rsds WHERE datasource = @datasource AND logsys = @logsys INTO @DATA(ds_there).
        IF ds_there = abap_true.
          cl_rsds_rsds=>create_object( EXPORTING i_datasource = datasource i_logsys = logsys i_modify = 'X'
                                       RECEIVING r_r_datasource = DATA(ds) EXCEPTIONS OTHERS = 1 ).
          IF sy-subrc = 0.
            ds->if_rso_tlogo_maintain~delete( IMPORTING e_subrc = subrc ).
            note( |RSDS { datasource } deleted, subrc { subrc }| ).
          ELSE.
            fail( |RSDS { datasource } { sy_text( ) }| ).
          ENDIF.
        ENDIF.
        IF adso_there = abap_true.
          cl_rso_adso_api=>delete( EXPORTING i_adsonm = adso i_force_deletion = abap_true ).
          note( |ADSO { adso } deleted| ).
        ENDIF.
        COMMIT WORK AND WAIT.
        SELECT SINGLE @abap_true FROM rsbasidoc WHERE slogsys = @logsys INTO @DATA(lsys_there).
        IF lsys_there = abap_true.
          CALL FUNCTION 'RSAR_LOGICAL_SYSTEM_DELETE'
            EXPORTING i_logsys = CONV rsa_logsys( logsys ) i_force_delete = 'X' i_no_transport = 'X' i_no_popup = 'X'
            EXCEPTIONS OTHERS = 1.
          IF sy-subrc = 0.
            note( |LSYS { logsys } deleted| ).
          ELSE.
            fail( |LSYS { logsys } { sy_text( ) }| ).
          ENDIF.
          COMMIT WORK AND WAIT.
        ENDIF.
        SELECT SINGLE @abap_true FROM rsdarea WHERE infoarea = @area INTO @DATA(area_there).
        IF area_there = abap_true.
          CALL FUNCTION 'RSAPI_AREA_DELETE' EXPORTING i_nodename = CONV rsawbnfoldernm( area ) EXCEPTIONS OTHERS = 1.
          IF sy-subrc = 0.
            note( |AREA { area } deleted| ).
          ELSE.
            fail( |AREA { area } { sy_text( ) }| ).
          ENDIF.
        ENDIF.
      CATCH cx_root INTO DATA(x).
        fail( |DROP { why( x ) }| ).
    ENDTRY.
  ENDMETHOD.
ENDCLASS.
