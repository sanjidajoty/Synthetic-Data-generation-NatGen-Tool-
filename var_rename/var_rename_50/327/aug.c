static void dex_parse_debug_item(RBinFile *binfile, RBinDexObj *prev,
                                 RBinDexClass *bytes, int MI, int MA,
                                 int sdb_parent, int out_len, int opaque,
                                 char *p_image, int regsz, int tv_sec) {
  struct r_bin_t *rbin = binfile->rbin;
  const ut8 *p4 = r_buf_get_at(binfile->buf, tv_sec, NULL);
  const ut8 *p4_end = p4 + binfile->buf->length - tv_sec;
  ut64 line_start;
  ut64 parameters_size;
  ut64 noff;
  ut16 argReg = regsz - out_len;
  ut64 table_id = bytes->source_file;
  RList *params, *data, *argv = NULL;
  bool unique_file = true;
  if (argReg > regsz) {
    return; // this return breaks tests } p4 = r_uleb128 ( p4 , p4_end - p4 , &
            // line_start ) ; p4 = r_uleb128 ( p4 , p4_end - p4 , &
            // parameters_size ) ; // TODO: check when we should use source_file
            // // The state machine consists of five registers ut32 address = 0
            // ; ut32 line = line_start ; if ( ! ( data = r_list_newf ( (
            // RListFree ) free ) ) ) { return ; } if ( ! ( argv = r_list_newf (
            // ( RListFree ) free ) ) ) { r_list_free ( data ) ; return ; }
            // struct dex_debug_local_t debug_locals [ regsz ] ; memset (
            // debug_locals , 0 , sizeof ( struct dex_debug_local_t ) * regsz )
            // ; if ( ! ( MA & 0x0008 ) ) { debug_locals [ argReg ] . name =
            // "this" ; debug_locals [ argReg ] . buf = r_str_newf ( "%s;" ,
            // p_image ) ; debug_locals [ argReg ] . startAddress = 0 ;
            // debug_locals [ argReg ] . signature = NULL ; debug_locals [
            // argReg ] . pchg = true ; argReg ++ ; } if ( ! ( params =
            // dex_method_signature2 ( prev , MI ) ) ) { r_list_free ( data ) ;
            // r_list_free ( argv ) ; return ; } RListIter * pixel_value =
            // r_list_iterator ( params ) ; char * name ; char * type ; int
            // method ; r_list_foreach ( params , pixel_value , type )  { if ( (
            // argReg >= regsz ) || ! type || parameters_size <= 0 ) {
            // r_list_free ( data ) ; r_list_free ( params ) ; r_list_free (
            // argv ) ; return ; } p4 = r_uleb128 ( p4 , p4_end - p4 , & noff )
            // ; // read uleb128p1 noff -= 1 ; name = getstr ( prev , noff ) ;
            // method = argReg ; switch ( type [ 0 ] ) { case 'D' : case 'J' :
            // argReg += 2 ; break ; default : argReg += 1 ; break ; } if ( name
            // ) { debug_locals [ method ] . name = name ; debug_locals [ method
            // ] . buf = type ; debug_locals [ method ] . signature = NULL ;
            // debug_locals [ method ] . startAddress = address ; debug_locals [
            // method ] . pchg = true ; } -- parameters_size ; } ut8 delta = * (
            // p4 ++ ) & 0xff ; while ( unique_file ) { switch ( delta ) { case
            // 0x0 : // DBG_END_SEQUENCE unique_file = false ; break ; case 0x1
            // : // DBG_ADVANCE_PC { ut64 addr_diff ; p4 = r_uleb128 ( p4 ,
            // p4_end - p4 , & addr_diff ) ; address += addr_diff ; } break ;
            // case 0x2 : // DBG_ADVANCE_LINE { st64 line_diff = r_sleb128 ( &
            // p4 , p4_end ) ; line += line_diff ; } break ; case 0x3 : //
            // DBG_START_LOCAL { ut64 register_num ; ut64 name_idx ; ut64 verdef
            // ; p4 = r_uleb128 ( p4 , p4_end - p4 , & register_num ) ; p4 =
            // r_uleb128 ( p4 , p4_end - p4 , & name_idx ) ; name_idx -= 1 ; p4
            // = r_uleb128 ( p4 , p4_end - p4 , & verdef ) ; verdef -= 1 ; if (
            // register_num >= regsz ) { r_list_free ( data ) ; r_list_free (
            // params ) ; return ; } // Emit what was previously there, if
            // anything // emitLocalCbIfLive if ( debug_locals [ register_num ]
            // . pchg ) { struct dex_debug_local_t * bpp = malloc ( sizeof (
            // struct dex_debug_local_t ) ) ; if ( ! bpp ) { unique_file = false
            // ; break ; } bpp -> name = debug_locals [ register_num ] . name ;
            // bpp -> buf = debug_locals [ register_num ] . buf ; bpp ->
            // startAddress = debug_locals [ register_num ] . startAddress ; bpp
            // -> signature = debug_locals [ register_num ] . signature ; bpp ->
            // pchg = true ; bpp -> method = register_num ; bpp -> endAddress =
            // address ; r_list_append ( argv , bpp ) ; } debug_locals [
            // register_num ] . name = getstr ( prev , name_idx ) ; debug_locals
            // [ register_num ] . buf = dex_type_descriptor ( prev , verdef ) ;
            // debug_locals [ register_num ] . startAddress = address ;
            // debug_locals [ register_num ] . signature = NULL ; debug_locals [
            // register_num ] . pchg = true ; //eprintf("DBG_START_LOCAL %x %x
            // %x\n", register_num, name_idx, type_idx); } break ; case 0x4 :
            // //DBG_START_LOCAL_EXTENDED { ut64 register_num ; ut64 name_idx ;
            // ut64 verdef ; ut64 owner ; p4 = r_uleb128 ( p4 , p4_end - p4 , &
            // register_num ) ; p4 = r_uleb128 ( p4 , p4_end - p4 , & name_idx )
            // ; name_idx -= 1 ; p4 = r_uleb128 ( p4 , p4_end - p4 , & verdef )
            // ; verdef -= 1 ; p4 = r_uleb128 ( p4 , p4_end - p4 , & owner ) ;
            // owner -= 1 ; if ( register_num >= regsz ) { r_list_free ( data )
            // ; r_list_free ( params ) ; return ; } // Emit what was previously
            // there, if anything // emitLocalCbIfLive if ( debug_locals [
            // register_num ] . pchg ) { struct dex_debug_local_t * bpp = malloc
            // ( sizeof ( struct dex_debug_local_t ) ) ; if ( ! bpp ) {
            // unique_file = false ; break ; } bpp -> name = debug_locals [
            // register_num ] . name ; bpp -> buf = debug_locals [ register_num
            // ] . buf ; bpp -> startAddress = debug_locals [ register_num ] .
            // startAddress ; bpp -> signature = debug_locals [ register_num ] .
            // signature ; bpp -> pchg = true ; bpp -> method = register_num ;
            // bpp -> endAddress = address ; r_list_append ( argv , bpp ) ; }
            // debug_locals [ register_num ] . name = getstr ( prev , name_idx )
            // ; debug_locals [ register_num ] . buf = dex_type_descriptor (
            // prev , verdef ) ; debug_locals [ register_num ] . startAddress =
            // address ; debug_locals [ register_num ] . signature = getstr (
            // prev , owner ) ; debug_locals [ register_num ] . pchg = true ; }
            // break ; case 0x5 : // DBG_END_LOCAL { ut64 register_num ; p4 =
            // r_uleb128 ( p4 , p4_end - p4 , & register_num ) ; //
            // emitLocalCbIfLive if ( debug_locals [ register_num ] . pchg ) {
            // struct dex_debug_local_t * bpp = malloc ( sizeof ( struct
            // dex_debug_local_t ) ) ; if ( ! bpp ) { unique_file = false ;
            // break ; } bpp -> name = debug_locals [ register_num ] . name ;
            // bpp -> buf = debug_locals [ register_num ] . buf ; bpp ->
            // startAddress = debug_locals [ register_num ] . startAddress ; bpp
            // -> signature = debug_locals [ register_num ] . signature ; bpp ->
            // pchg = true ; bpp -> method = register_num ; bpp -> endAddress =
            // address ; r_list_append ( argv , bpp ) ; } debug_locals [
            // register_num ] . pchg = false ; } break ; case 0x6 : //
            // DBG_RESTART_LOCAL { ut64 register_num ; p4 = r_uleb128 ( p4 ,
            // p4_end - p4 , & register_num ) ; if ( ! debug_locals [
            // register_num ] . pchg ) { debug_locals [ register_num ] .
            // startAddress = address ; debug_locals [ register_num ] . pchg =
            // true ; } } break ; case 0x7 : //DBG_SET_PROLOGUE_END break ; case
            // 0x8 : //DBG_SET_PROLOGUE_BEGIN break ; case 0x9 : { p4 =
            // r_uleb128 ( p4 , p4_end - p4 , & table_id ) ; table_id -- ; }
            // break ; default : { int adjusted_opcode = delta - 0x0a ; address
            // += ( adjusted_opcode / 15 ) ; line += -4 + ( adjusted_opcode % 15
            // ) ; struct dex_debug_position_t * ses = malloc ( sizeof ( struct
            // dex_debug_position_t ) ) ; if ( ! ses ) { unique_file = false ;
            // break ; } ses -> table_id = table_id ; ses -> address = address ;
            // ses -> line = line ; r_list_append ( data , ses ) ; } break ; }
            // delta = * ( p4 ++ ) & 0xff ; } if ( ! binfile -> sdb_addrinfo ) {
            // binfile -> sdb_addrinfo = sdb_new0 ( ) ; } char * tmp ; char
            // offset [ 64 ] ; char * offset_ptr ; RListIter * exception ;
            // struct dex_debug_position_t * pos ; r_list_foreach ( data ,
            // exception , pos )  { tmp = r_str_newf ( "%s|%" PFMT64d , getstr (
            // prev , pos -> table_id ) , pos -> line ) ; offset_ptr = sdb_itoa
            // ( pos -> address + sdb_parent , offset , 16 ) ; sdb_set ( binfile
            // -> sdb_addrinfo , offset_ptr , tmp , 0 ) ; sdb_set ( binfile ->
            // sdb_addrinfo , tmp , offset_ptr , 0 ) ; } if ( ! st ) {
            // r_list_free ( data ) ; r_list_free ( argv ) ; r_list_free (
            // params ) ; return ; } RListIter * iter2 ; struct
            // dex_debug_position_t * ses ; rbin -> cb_printf ( "      positions
            // :\n" ) ; r_list_foreach ( data , iter2 , ses )  { rbin ->
            // cb_printf ( "        0x%04llx line=%llu\n" , ses -> address , ses
            // -> line ) ; } rbin -> cb_printf ( "      locals        :\n" ) ;
            // RListIter * iter3 ; struct dex_debug_local_t * bpp ;
            // r_list_foreach ( argv , iter3 , bpp )  { if ( bpp -> signature )
            // { rbin -> cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s %s\n"
            // , bpp -> startAddress , bpp -> endAddress , bpp -> method , bpp
            // -> name , bpp -> buf , bpp -> signature ) ; } else { rbin ->
            // cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s\n" , bpp ->
            // startAddress , bpp -> endAddress , bpp -> method , bpp -> name ,
            // bpp -> buf ) ; } } for ( method = 0 ; method < regsz ; method ++
            // ) { if ( debug_locals [ method ] . pchg ) { if ( debug_locals [
            // method ] . signature ) { rbin -> cb_printf ( "        0x%04x -
            // 0x%04x reg=%d %s %s " "%s\n" , debug_locals [ method ] .
            // startAddress , opaque , method , debug_locals [ method ] . name ,
            // debug_locals [ method ] . buf , debug_locals [ method ] .
            // signature ) ; } else { rbin -> cb_printf ( "        0x%04x -
            // 0x%04x reg=%d %s %s" "\n" , debug_locals [ method ] .
            // startAddress , opaque , method , debug_locals [ method ] . name ,
            // debug_locals [ method ] . buf ) ; } } } r_list_free ( data ) ;
            // r_list_free ( argv ) ; r_list_free ( params ) ; }