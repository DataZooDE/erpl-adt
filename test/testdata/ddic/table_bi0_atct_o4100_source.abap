@EndUserText.label : 'ODS Object 0TCT_O41 : Active Records'
@AbapCatalog.enhancement.category : #NOT_EXTENSIBLE
@AbapCatalog.tableCategory : #TRANSPARENT
@AbapCatalog.deliveryClass : #A
@AbapCatalog.dataMaintenance : #RESTRICTED
define table /bi0/atct_o4100 {

  key tctdmuid   : /bi0/oitctdmuid not null;
  key tctparprov : /bi0/oitctparprov not null;
  key tctstepuid : /bi0/oitctstepuid not null;
  key tctsysid   : /bi0/oitctsysid not null;
  key tctpartype : /bi0/oitctpartype not null;
  key tctobjvers : /bi0/oitctobjvers not null;
  recordmode     : rodmupdmod not null;
  tctusernm      : /bi0/oitctusernm not null;
  calday         : /bi0/oicalday not null;
  dateto         : /bi0/oidateto not null;
  datefrom       : /bi0/oidatefrom not null;
  tctstatobj     : /bi0/oitctstatobj not null;
  tctbwotype     : /bi0/oitctbwotype not null;

}