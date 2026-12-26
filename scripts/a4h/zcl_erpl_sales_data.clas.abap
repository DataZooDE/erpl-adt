"! Demo rows for ADSO ZERPL_SAL, run by load_sales_data.py. Writes with RSDSO_WRITE_API and activates, so that
"! query ZERPL_Q_SALES has data; the rows are made up. Customers and products are existing NetWeaver demo master
"! data: no SID and no master data is created (i_allow_new_sids = false). LOAD is idempotent: rows that are
"! already there as expected are kept, else the ADSO's rows are deleted (record mode D) and written again.
"! SAP-internal API without a release contract: meant for the A4H trial (SAP_BW 816) only.
CLASS zcl_erpl_sales_data DEFINITION PUBLIC FINAL CREATE PUBLIC.
  PUBLIC SECTION.
    INTERFACES if_oo_adt_classrun.
  PRIVATE SECTION.
    CONSTANTS: mode TYPE string VALUE `__MODE__`,
               adso TYPE rsoadsonm VALUE 'ZERPL_SAL'.
    TYPES rows TYPE STANDARD TABLE OF /bic/azerpl_sal2 WITH DEFAULT KEY.
    DATA out TYPE REF TO if_oo_adt_classrun_out.
    METHODS note IMPORTING line TYPE string.
    METHODS fail IMPORTING line TYPE string.
    METHODS expected RETURNING VALUE(result) TYPE rows.
    METHODS present RETURNING VALUE(result) TYPE rows.
    METHODS write IMPORTING data TYPE rows RETURNING VALUE(ok) TYPE abap_bool.
    METHODS load.
    METHODS clean RETURNING VALUE(ok) TYPE abap_bool.
    METHODS status.
ENDCLASS.


CLASS zcl_erpl_sales_data IMPLEMENTATION.
  METHOD if_oo_adt_classrun~main.
    me->out = out.
    CASE mode.
      WHEN `LOAD`.
        load( ).
      WHEN `CLEAN`.
        IF clean( ) = abap_true.
          note( |{ lines( present( ) ) } rows left| ).
        ENDIF.
      WHEN OTHERS.
        status( ).
    ENDCASE.
    out->write( `FLOW END` ).
  ENDMETHOD.

  METHOD note.
    out->write( |FLOW OK { line }| ).
  ENDMETHOD.

  METHOD fail.
    out->write( |FLOW FAILED { line }| ).
  ENDMETHOD.

  METHOD expected.
    " 30 rows: 10 customers, a product and a day each, EUR and USD in turn, round amounts.
    DATA(customers) = VALUE string_table( ( `0000001000` ) ( `0000001001` ) ( `0000001050` ) ( `0000001300` )
                                          ( `0000001500` ) ( `0000001650` ) ( `0000002000` ) ( `0000002100` )
                                          ( `0000002210` ) ( `0000002500` ) ).
    DATA(products) = VALUE string_table( ( `HT1000` ) ( `HT1001` ) ( `HT1020` ) ( `HT1021` ) ( `HT1030` )
                                         ( `HT1036` ) ( `CN00S1` ) ( `CN00S2` ) ( `CN0400` ) ( `CN0600` ) ).
    DATA day TYPE d VALUE '20261201'.
    DO 30 TIMES.
      DATA(i) = sy-index - 1.
      APPEND VALUE #( d_nw_sold = customers[ i MOD 10 + 1 ]
                      d_nw_prod = products[ ( i * 3 ) MOD 10 + 1 ]
                      calday    = day + i
                      currency  = COND #( WHEN i MOD 2 = 0 THEN 'EUR' ELSE 'USD' )
                      d_nw_netv = ( i + 1 ) * 100 ) TO result.
    ENDDO.
    SORT result BY d_nw_sold d_nw_prod calday.
  ENDMETHOD.

  METHOD present.
    SELECT * FROM /bic/azerpl_sal2 INTO TABLE @result.
    " Activation stores record mode N; what is compared are the fields of the row.
    MODIFY result FROM VALUE #( ) TRANSPORTING recordmode WHERE recordmode <> space.
    SORT result BY d_nw_sold d_nw_prod calday.
  ENDMETHOD.

  METHOD write.
    DATA lines_inserted TYPE i.
    DATA messages TYPE rs_t_msg.
    CALL FUNCTION 'RSDSO_WRITE_API'
      EXPORTING  i_adsonm           = adso
                 i_allow_new_sids   = abap_false
                 i_activate_data    = abap_true
                 it_data            = data
      IMPORTING  e_lines_inserted   = lines_inserted
                 et_msg             = messages
      EXCEPTIONS write_failed       = 1
                 activation_failed  = 2
                 datastore_not_found = 3
                 OTHERS             = 4.
    DATA(rc) = sy-subrc.
    LOOP AT messages INTO DATA(m) WHERE msgty CA 'EAX'.
      MESSAGE ID m-msgid TYPE 'S' NUMBER m-msgno WITH m-msgv1 m-msgv2 m-msgv3 m-msgv4 INTO DATA(text).
      fail( |{ m-msgid } { m-msgno }: { text }| ).
    ENDLOOP.
    IF rc <> 0.
      fail( |RSDSO_WRITE_API sy-subrc { rc } (1 write, 2 activation, 3 no such ADSO)| ).
      RETURN.
    ENDIF.
    COMMIT WORK AND WAIT.
    note( |{ lines_inserted } rows written and activated| ).
    ok = abap_true.
  ENDMETHOD.

  METHOD load.
    DATA(want) = expected( ).
    IF present( ) = want.
      note( |{ lines( want ) } rows already there, nothing written| ).
      RETURN.
    ENDIF.
    IF clean( ) = abap_false.
      RETURN.
    ENDIF.
    IF write( want ) = abap_true.
      DATA(now) = present( ).
      IF now = want.
        note( |{ lines( now ) } rows in the active table| ).
      ELSE.
        fail( |{ lines( now ) } rows in the active table, { lines( want ) } expected| ).
      ENDIF.
    ENDIF.
  ENDMETHOD.

  METHOD clean.
    " Deletes what is in the active table by writing it again with record mode D.
    DATA(old) = present( ).
    IF old IS INITIAL.
      ok = abap_true.
      RETURN.
    ENDIF.
    LOOP AT old ASSIGNING FIELD-SYMBOL(<row>).
      <row>-recordmode = 'D'.
    ENDLOOP.
    IF write( old ) = abap_false.
      RETURN.
    ENDIF.
    DATA(left) = lines( present( ) ).
    IF left <> 0.
      fail( |{ left } rows left after deleting| ).
      RETURN.
    ENDIF.
    note( |{ lines( old ) } rows deleted| ).
    ok = abap_true.
  ENDMETHOD.

  METHOD status.
    DATA(now) = present( ).
    note( |{ lines( now ) } rows in the active table, { COND #( WHEN now = expected( ) THEN `as expected`
                                                                  ELSE `not the demo rows` ) }| ).
    LOOP AT now INTO DATA(row) TO 5.
      out->write( |{ row-d_nw_sold } { row-d_nw_prod } { row-calday } { row-currency } { row-d_nw_netv }| ).
    ENDLOOP.
  ENDMETHOD.
ENDCLASS.
