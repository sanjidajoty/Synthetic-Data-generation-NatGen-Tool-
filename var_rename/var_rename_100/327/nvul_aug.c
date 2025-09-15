static void dex_parse_debug_item(RBinFile *resno, RBinDexObj *t,
                                 RBinDexClass *proto, int MI, int MA, int rc,
                                 int in, int addr, char *sockfd, int top,
                                 int page) {
  struct r_bin_t *retval = resno->retval;
  const ut8 *rotated_image = r_buf_get_at(resno->buf, page, NULL);
  const ut8 *ldblk = rotated_image + resno->buf->length - page;
  ut64 rlvlno;
  ut64 csum;
  ut64 req;
  ut16 argReg = top - in;
  ut64 text = proto->source_file;
  RList *z, *shdr, *field = NULL;
  bool prog = true;
  if (argReg > top) {
    return; // this return breaks tests } rotated_image = r_uleb128 (
            // rotated_image , ldblk - rotated_image , & rlvlno ) ;
            // rotated_image = r_uleb128 ( rotated_image , ldblk - rotated_image
            // , & csum ) ; // TODO: check when we should use source_file // The
            // state machine consists of five registers ut32 shift = 0 ; ut32
            // quantum = rlvlno ; if ( ! ( shdr = r_list_newf ( ( RListFree )
            // free ) ) ) { return ; } if ( ! ( field = r_list_newf ( (
            // RListFree ) free ) ) ) { r_list_free ( shdr ) ; return ; } struct
            // dex_debug_local_t j [ top ] ; memset ( j , 0 , sizeof ( struct
            // dex_debug_local_t ) * top ) ; if ( ! ( MA & 0x0008 ) ) { j [
            // argReg ] . packets = "this" ; j [ argReg ] . delta = r_str_newf (
            // "%s;" , sockfd ) ; j [ argReg ] . startAddress = 0 ; j [ argReg ]
            // . module = NULL ; j [ argReg ] . bit = true ; argReg ++ ; } if (
            // ! ( z = dex_method_signature2 ( t , MI ) ) ) { r_list_free ( shdr
            // ) ; r_list_free ( field ) ; return ; } RListIter * avpkt =
            // r_list_iterator ( z ) ; char * packets ; char * channels ; int
            // height ; r_list_foreach ( z , avpkt , channels )  { if ( ( argReg
            // >= top ) || ! channels || csum <= 0 ) { r_list_free ( shdr ) ;
            // r_list_free ( z ) ; r_list_free ( field ) ; return ; }
            // rotated_image = r_uleb128 ( rotated_image , ldblk - rotated_image
            // , & req ) ; // read uleb128p1 req -= 1 ; packets = getstr ( t ,
            // req ) ; height = argReg ; switch ( channels [ 0 ] ) { case 'D' :
            // case 'J' : argReg += 2 ; break ; default : argReg += 1 ; break ;
            // } if ( packets ) { j [ height ] . packets = packets ; j [ height
            // ] . delta = channels ; j [ height ] . module = NULL ; j [ height
            // ] . startAddress = shift ; j [ height ] . bit = true ; } -- csum
            // ; } if ( rotated_image <= 0 ) { return ; } ut8 sp = * (
            // rotated_image ++ ) & 0xff ; while ( prog ) { switch ( sp ) { case
            // 0x0 : // DBG_END_SEQUENCE prog = false ; break ; case 0x1 : //
            // DBG_ADVANCE_PC { ut64 mng_info ; rotated_image = r_uleb128 (
            // rotated_image , ldblk - rotated_image , & mng_info ) ; shift +=
            // mng_info ; } break ; case 0x2 : // DBG_ADVANCE_LINE { st64 intf =
            // r_sleb128 ( & rotated_image , ldblk ) ; quantum += intf ; } break
            // ; case 0x3 : // DBG_START_LOCAL { ut64 sa ; ut64 ymax ; ut64
            // runes ; rotated_image = r_uleb128 ( rotated_image , ldblk -
            // rotated_image , & sa ) ; rotated_image = r_uleb128 (
            // rotated_image , ldblk - rotated_image , & ymax ) ; ymax -= 1 ;
            // rotated_image = r_uleb128 ( rotated_image , ldblk - rotated_image
            // , & runes ) ; runes -= 1 ; if ( sa >= top ) { r_list_free ( shdr
            // ) ; r_list_free ( z ) ; return ; } // Emit what was previously
            // there, if anything // emitLocalCbIfLive if ( j [ sa ] . bit ) {
            // struct dex_debug_local_t * end = malloc ( sizeof ( struct
            // dex_debug_local_t ) ) ; if ( ! end ) { prog = false ; break ; }
            // end -> packets = j [ sa ] . packets ; end -> delta = j [ sa ] .
            // delta ; end -> startAddress = j [ sa ] . startAddress ; end ->
            // module = j [ sa ] . module ; end -> bit = true ; end -> height =
            // sa ; end -> endAddress = shift ; r_list_append ( field , end ) ;
            // } j [ sa ] . packets = getstr ( t , ymax ) ; j [ sa ] . delta =
            // dex_type_descriptor ( t , runes ) ; j [ sa ] . startAddress =
            // shift ; j [ sa ] . module = NULL ; j [ sa ] . bit = true ;
            // //eprintf("DBG_START_LOCAL %x %x %x\n", register_num, name_idx,
            // type_idx); } break ; case 0x4 : //DBG_START_LOCAL_EXTENDED { ut64
            // sa ; ut64 ymax ; ut64 runes ; ut64 psd_info ; rotated_image =
            // r_uleb128 ( rotated_image , ldblk - rotated_image , & sa ) ;
            // rotated_image = r_uleb128 ( rotated_image , ldblk - rotated_image
            // , & ymax ) ; ymax -= 1 ; rotated_image = r_uleb128 (
            // rotated_image , ldblk - rotated_image , & runes ) ; runes -= 1 ;
            // rotated_image = r_uleb128 ( rotated_image , ldblk - rotated_image
            // , & psd_info ) ; psd_info -= 1 ; if ( sa >= top ) { r_list_free (
            // shdr ) ; r_list_free ( z ) ; return ; } // Emit what was
            // previously there, if anything // emitLocalCbIfLive if ( j [ sa ]
            // . bit ) { struct dex_debug_local_t * end = malloc ( sizeof (
            // struct dex_debug_local_t ) ) ; if ( ! end ) { prog = false ;
            // break ; } end -> packets = j [ sa ] . packets ; end -> delta = j
            // [ sa ] . delta ; end -> startAddress = j [ sa ] . startAddress ;
            // end -> module = j [ sa ] . module ; end -> bit = true ; end ->
            // height = sa ; end -> endAddress = shift ; r_list_append ( field ,
            // end ) ; } j [ sa ] . packets = getstr ( t , ymax ) ; j [ sa ] .
            // delta = dex_type_descriptor ( t , runes ) ; j [ sa ] .
            // startAddress = shift ; j [ sa ] . module = getstr ( t , psd_info
            // ) ; j [ sa ] . bit = true ; } break ; case 0x5 : // DBG_END_LOCAL
            // { ut64 sa ; rotated_image = r_uleb128 ( rotated_image , ldblk -
            // rotated_image , & sa ) ; // emitLocalCbIfLive if ( j [ sa ] . bit
            // ) { struct dex_debug_local_t * end = malloc ( sizeof ( struct
            // dex_debug_local_t ) ) ; if ( ! end ) { prog = false ; break ; }
            // end -> packets = j [ sa ] . packets ; end -> delta = j [ sa ] .
            // delta ; end -> startAddress = j [ sa ] . startAddress ; end ->
            // module = j [ sa ] . module ; end -> bit = true ; end -> height =
            // sa ; end -> endAddress = shift ; r_list_append ( field , end ) ;
            // } j [ sa ] . bit = false ; } break ; case 0x6 : //
            // DBG_RESTART_LOCAL { ut64 sa ; rotated_image = r_uleb128 (
            // rotated_image , ldblk - rotated_image , & sa ) ; if ( ! j [ sa ]
            // . bit ) { j [ sa ] . startAddress = shift ; j [ sa ] . bit = true
            // ; } } break ; case 0x7 : //DBG_SET_PROLOGUE_END break ; case 0x8
            // : //DBG_SET_PROLOGUE_BEGIN break ; case 0x9 : { rotated_image =
            // r_uleb128 ( rotated_image , ldblk - rotated_image , & text ) ;
            // text -- ; } break ; default : { int pixels = sp - 0x0a ; shift +=
            // ( pixels / 15 ) ; quantum += -4 + ( pixels % 15 ) ; struct
            // dex_debug_position_t * sym = malloc ( sizeof ( struct
            // dex_debug_position_t ) ) ; if ( ! sym ) { prog = false ; break ;
            // } sym -> text = text ; sym -> shift = shift ; sym -> quantum =
            // quantum ; r_list_append ( shdr , sym ) ; } break ; } sp = * (
            // rotated_image ++ ) & 0xff ; } if ( ! resno -> sdb_addrinfo ) {
            // resno -> sdb_addrinfo = sdb_new0 ( ) ; } char * gamma ; char
            // maxval [ 64 ] ; char * iov_base ; RListIter * byte ; struct
            // dex_debug_position_t * buf_len ; r_list_foreach ( shdr , byte ,
            // buf_len )  { gamma = r_str_newf ( "%s|%" PFMT64d , getstr ( t ,
            // buf_len -> text ) , buf_len -> quantum ) ; iov_base = sdb_itoa (
            // buf_len -> shift + rc , maxval , 16 ) ; sdb_set ( resno ->
            // sdb_addrinfo , iov_base , gamma , 0 ) ; sdb_set ( resno ->
            // sdb_addrinfo , gamma , iov_base , 0 ) ; } if ( ! den ) {
            // r_list_free ( shdr ) ; r_list_free ( field ) ; r_list_free ( z )
            // ; return ; } RListIter * dexdump ; struct dex_debug_position_t *
            // sym ; retval -> cb_printf ( "      positions     :\n" ) ;
            // r_list_foreach ( shdr , dexdump , sym )  { retval -> cb_printf (
            // "        0x%04llx line=%llu\n" , sym -> shift , sym -> quantum )
            // ; } retval -> cb_printf ( "      locals        :\n" ) ; RListIter
            // * sbuf ; struct dex_debug_local_t * end ; r_list_foreach ( field
            // , sbuf , end )  { if ( end -> module ) { retval -> cb_printf ( "
            // 0x%04x - 0x%04x reg=%d %s %s %s\n" , end -> startAddress , end ->
            // endAddress , end -> height , end -> packets , end -> delta , end
            // -> module ) ; } else { retval -> cb_printf ( "        0x%04x -
            // 0x%04x reg=%d %s %s\n" , end -> startAddress , end -> endAddress
            // , end -> height , end -> packets , end -> delta ) ; } } for (
            // height = 0 ; height < top ; height ++ ) { if ( j [ height ] . bit
            // ) { if ( j [ height ] . module ) { retval -> cb_printf ( " 0x%04x
            // - 0x%04x reg=%d %s %s " "%s\n" , j [ height ] . startAddress ,
            // addr , height , j [ height ] . packets , j [ height ] . delta , j
            // [ height ] . module ) ; } else { retval -> cb_printf ( " 0x%04x -
            // 0x%04x reg=%d %s %s" "\n" , j [ height ] . startAddress , addr ,
            // height , j [ height ] . packets , j [ height ] . delta ) ; } } }
            // r_list_free ( shdr ) ; r_list_free ( field ) ; r_list_free ( z )
            // ; }