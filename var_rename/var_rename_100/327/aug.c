static void dex_parse_debug_item(RBinFile *end, RBinDexObj *unique_file,
                                 RBinDexClass *group, int MI, int MA,
                                 int buf_len, int magick_restrict, int need,
                                 char *token, int threshold_view, int verdef) {
  struct r_bin_t *scale = end->scale;
  const ut8 *indexes = r_buf_get_at(end->buf, verdef, NULL);
  const ut8 *blue = indexes + end->buf->length - verdef;
  ut64 shdr;
  ut64 next_in;
  ut64 vector;
  ut16 argReg = threshold_view - magick_restrict;
  ut64 path = group->source_file;
  RList *resno, *intf, *alpha = NULL;
  bool protocol = true;
  if (argReg > threshold_view) {
    return; // this return breaks tests } indexes = r_uleb128 ( indexes , blue -
            // indexes , & shdr ) ; indexes = r_uleb128 ( indexes , blue -
            // indexes , & next_in ) ; // TODO: check when we should use
            // source_file // The state machine consists of five registers ut32
            // namelen = 0 ; ut32 k = shdr ; if ( ! ( intf = r_list_newf ( (
            // RListFree ) free ) ) ) { return ; } if ( ! ( alpha = r_list_newf
            // ( ( RListFree ) free ) ) ) { r_list_free ( intf ) ; return ; }
            // struct dex_debug_local_t dest [ threshold_view ] ; memset ( dest
            // , 0 , sizeof ( struct dex_debug_local_t ) * threshold_view ) ; if
            // ( ! ( MA & 0x0008 ) ) { dest [ argReg ] . dev = "this" ; dest [
            // argReg ] . length = r_str_newf ( "%s;" , token ) ; dest [ argReg
            // ] . startAddress = 0 ; dest [ argReg ] . std = NULL ; dest [
            // argReg ] . config = true ; argReg ++ ; } if ( ! ( resno =
            // dex_method_signature2 ( unique_file , MI ) ) ) { r_list_free (
            // intf ) ; r_list_free ( alpha ) ; return ; } RListIter * tile =
            // r_list_iterator ( resno ) ; char * dev ; char * option ; int
            // minlen ; r_list_foreach ( resno , tile , option )  { if ( (
            // argReg >= threshold_view ) || ! option || next_in <= 0 ) {
            // r_list_free ( intf ) ; r_list_free ( resno ) ; r_list_free (
            // alpha ) ; return ; } indexes = r_uleb128 ( indexes , blue -
            // indexes , & vector ) ; // read uleb128p1 vector -= 1 ; dev =
            // getstr ( unique_file , vector ) ; minlen = argReg ; switch (
            // option [ 0 ] ) { case 'D' : case 'J' : argReg += 2 ; break ;
            // default : argReg += 1 ; break ; } if ( dev ) { dest [ minlen ] .
            // dev = dev ; dest [ minlen ] . length = option ; dest [ minlen ] .
            // std = NULL ; dest [ minlen ] . startAddress = namelen ; dest [
            // minlen ] . config = true ; } -- next_in ; } ut8 err = * ( indexes
            // ++ ) & 0xff ; while ( protocol ) { switch ( err ) { case 0x0 : //
            // DBG_END_SEQUENCE protocol = false ; break ; case 0x1 : //
            // DBG_ADVANCE_PC { ut64 sym_count ; indexes = r_uleb128 ( indexes ,
            // blue - indexes , & sym_count ) ; namelen += sym_count ; } break ;
            // case 0x2 : // DBG_ADVANCE_LINE { st64 endp = r_sleb128 ( &
            // indexes , blue ) ; k += endp ; } break ; case 0x3 : //
            // DBG_START_LOCAL { ut64 ldblk ; ut64 pmt ; ut64 arg ; indexes =
            // r_uleb128 ( indexes , blue - indexes , & ldblk ) ; indexes =
            // r_uleb128 ( indexes , blue - indexes , & pmt ) ; pmt -= 1 ;
            // indexes = r_uleb128 ( indexes , blue - indexes , & arg ) ; arg -=
            // 1 ; if ( ldblk >= threshold_view ) { r_list_free ( intf ) ;
            // r_list_free ( resno ) ; return ; } // Emit what was previously
            // there, if anything // emitLocalCbIfLive if ( dest [ ldblk ] .
            // config ) { struct dex_debug_local_t * line = malloc ( sizeof (
            // struct dex_debug_local_t ) ) ; if ( ! line ) { protocol = false ;
            // break ; } line -> dev = dest [ ldblk ] . dev ; line -> length =
            // dest [ ldblk ] . length ; line -> startAddress = dest [ ldblk ] .
            // startAddress ; line -> std = dest [ ldblk ] . std ; line ->
            // config = true ; line -> minlen = ldblk ; line -> endAddress =
            // namelen ; r_list_append ( alpha , line ) ; } dest [ ldblk ] . dev
            // = getstr ( unique_file , pmt ) ; dest [ ldblk ] . length =
            // dex_type_descriptor ( unique_file , arg ) ; dest [ ldblk ] .
            // startAddress = namelen ; dest [ ldblk ] . std = NULL ; dest [
            // ldblk ] . config = true ; //eprintf("DBG_START_LOCAL %x %x %x\n",
            // register_num, name_idx, type_idx); } break ; case 0x4 :
            // //DBG_START_LOCAL_EXTENDED { ut64 ldblk ; ut64 pmt ; ut64 arg ;
            // ut64 test ; indexes = r_uleb128 ( indexes , blue - indexes , &
            // ldblk ) ; indexes = r_uleb128 ( indexes , blue - indexes , & pmt
            // ) ; pmt -= 1 ; indexes = r_uleb128 ( indexes , blue - indexes , &
            // arg ) ; arg -= 1 ; indexes = r_uleb128 ( indexes , blue - indexes
            // , & test ) ; test -= 1 ; if ( ldblk >= threshold_view ) {
            // r_list_free ( intf ) ; r_list_free ( resno ) ; return ; } // Emit
            // what was previously there, if anything // emitLocalCbIfLive if (
            // dest [ ldblk ] . config ) { struct dex_debug_local_t * line =
            // malloc ( sizeof ( struct dex_debug_local_t ) ) ; if ( ! line ) {
            // protocol = false ; break ; } line -> dev = dest [ ldblk ] . dev ;
            // line -> length = dest [ ldblk ] . length ; line -> startAddress =
            // dest [ ldblk ] . startAddress ; line -> std = dest [ ldblk ] .
            // std ; line -> config = true ; line -> minlen = ldblk ; line ->
            // endAddress = namelen ; r_list_append ( alpha , line ) ; } dest [
            // ldblk ] . dev = getstr ( unique_file , pmt ) ; dest [ ldblk ] .
            // length = dex_type_descriptor ( unique_file , arg ) ; dest [ ldblk
            // ] . startAddress = namelen ; dest [ ldblk ] . std = getstr (
            // unique_file , test ) ; dest [ ldblk ] . config = true ; } break ;
            // case 0x5 : // DBG_END_LOCAL { ut64 ldblk ; indexes = r_uleb128 (
            // indexes , blue - indexes , & ldblk ) ; // emitLocalCbIfLive if (
            // dest [ ldblk ] . config ) { struct dex_debug_local_t * line =
            // malloc ( sizeof ( struct dex_debug_local_t ) ) ; if ( ! line ) {
            // protocol = false ; break ; } line -> dev = dest [ ldblk ] . dev ;
            // line -> length = dest [ ldblk ] . length ; line -> startAddress =
            // dest [ ldblk ] . startAddress ; line -> std = dest [ ldblk ] .
            // std ; line -> config = true ; line -> minlen = ldblk ; line ->
            // endAddress = namelen ; r_list_append ( alpha , line ) ; } dest [
            // ldblk ] . config = false ; } break ; case 0x6 : //
            // DBG_RESTART_LOCAL { ut64 ldblk ; indexes = r_uleb128 ( indexes ,
            // blue - indexes , & ldblk ) ; if ( ! dest [ ldblk ] . config ) {
            // dest [ ldblk ] . startAddress = namelen ; dest [ ldblk ] . config
            // = true ; } } break ; case 0x7 : //DBG_SET_PROLOGUE_END break ;
            // case 0x8 : //DBG_SET_PROLOGUE_BEGIN break ; case 0x9 : { indexes
            // = r_uleb128 ( indexes , blue - indexes , & path ) ; path -- ; }
            // break ; default : { int stride = err - 0x0a ; namelen += ( stride
            // / 15 ) ; k += -4 + ( stride % 15 ) ; struct dex_debug_position_t
            // * argc = malloc ( sizeof ( struct dex_debug_position_t ) ) ; if (
            // ! argc ) { protocol = false ; break ; } argc -> path = path ;
            // argc -> namelen = namelen ; argc -> k = k ; r_list_append ( intf
            // , argc ) ; } break ; } err = * ( indexes ++ ) & 0xff ; } if ( !
            // end -> sdb_addrinfo ) { end -> sdb_addrinfo = sdb_new0 ( ) ; }
            // char * zfree ; char property [ 64 ] ; char * pixel_info ;
            // RListIter * iter ; struct dex_debug_position_t * read_property ;
            // r_list_foreach ( intf , iter , read_property )  { zfree =
            // r_str_newf ( "%s|%" PFMT64d , getstr ( unique_file ,
            // read_property -> path ) , read_property -> k ) ; pixel_info =
            // sdb_itoa ( read_property -> namelen + buf_len , property , 16 ) ;
            // sdb_set ( end -> sdb_addrinfo , pixel_info , zfree , 0 ) ;
            // sdb_set ( end -> sdb_addrinfo , zfree , pixel_info , 0 ) ; } if (
            // ! src_size ) { r_list_free ( intf ) ; r_list_free ( alpha ) ;
            // r_list_free ( resno ) ; return ; } RListIter * rbin ; struct
            // dex_debug_position_t * argc ; scale -> cb_printf ( " positions
            // :\n" ) ; r_list_foreach ( intf , rbin , argc )  { scale ->
            // cb_printf ( "        0x%04llx line=%llu\n" , argc -> namelen ,
            // argc -> k ) ; } scale -> cb_printf ( "      locals        :\n" )
            // ; RListIter * input ; struct dex_debug_local_t * line ;
            // r_list_foreach ( alpha , input , line )  { if ( line -> std ) {
            // scale -> cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s %s\n"
            // , line -> startAddress , line -> endAddress , line -> minlen ,
            // line -> dev , line -> length , line -> std ) ; } else { scale ->
            // cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s\n" , line ->
            // startAddress , line -> endAddress , line -> minlen , line -> dev
            // , line -> length ) ; } } for ( minlen = 0 ; minlen <
            // threshold_view ; minlen ++ ) { if ( dest [ minlen ] . config ) {
            // if ( dest [ minlen ] . std ) { scale -> cb_printf ( " 0x%04x -
            // 0x%04x reg=%d %s %s " "%s\n" , dest [ minlen ] . startAddress ,
            // need , minlen , dest [ minlen ] . dev , dest [ minlen ] . length
            // , dest [ minlen ] . std ) ; } else { scale -> cb_printf ( "
            // 0x%04x - 0x%04x reg=%d %s %s" "\n" , dest [ minlen ] .
            // startAddress , need , minlen , dest [ minlen ] . dev , dest [
            // minlen ] . length ) ; } } } r_list_free ( intf ) ; r_list_free (
            // alpha ) ; r_list_free ( resno ) ; }