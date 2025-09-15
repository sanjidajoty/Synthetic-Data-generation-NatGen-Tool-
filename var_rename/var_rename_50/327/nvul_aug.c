static void dex_parse_debug_item(RBinFile *binfile, RBinDexObj *z2,
                                 RBinDexClass *c, int MI, int MA, int paddr,
                                 int message, int runes, char *class_name,
                                 int vda_name, int user_nodemask) {
  struct r_bin_t *sign = binfile->sign;
  const ut8 *p4 = r_buf_get_at(binfile->buf, user_nodemask, NULL);
  const ut8 *p4_end = p4 + binfile->buf->length - user_nodemask;
  ut64 scanline;
  ut64 mask;
  ut64 param_type_idx;
  ut16 argReg = vda_name - message;
  ut64 code = c->source_file;
  RList *list, *vda_next, *emitted_debug_locals = NULL;
  bool keep = true;
  if (argReg > vda_name) {
    return; // this return breaks tests } p4 = r_uleb128 ( p4 , p4_end - p4 , &
            // scanline ) ; p4 = r_uleb128 ( p4 , p4_end - p4 , & mask ) ; //
            // TODO: check when we should use source_file // The state machine
            // consists of five registers ut32 address = 0 ; ut32 uid = scanline
            // ; if ( ! ( vda_next = r_list_newf ( ( RListFree ) free ) ) ) {
            // return ; } if ( ! ( emitted_debug_locals = r_list_newf ( (
            // RListFree ) free ) ) ) { r_list_free ( vda_next ) ; return ; }
            // struct dex_debug_local_t rs [ vda_name ] ; memset ( rs , 0 ,
            // sizeof ( struct dex_debug_local_t ) * vda_name ) ; if ( ! ( MA &
            // 0x0008 ) ) { rs [ argReg ] . size = "this" ; rs [ argReg ] .
            // packets = r_str_newf ( "%s;" , class_name ) ; rs [ argReg ] .
            // startAddress = 0 ; rs [ argReg ] . signature = NULL ; rs [ argReg
            // ] . notification = true ; argReg ++ ; } if ( ! ( list =
            // dex_method_signature2 ( z2 , MI ) ) ) { r_list_free ( vda_next )
            // ; r_list_free ( emitted_debug_locals ) ; return ; } RListIter *
            // tv_usec = r_list_iterator ( list ) ; char * size ; char * type ;
            // int reg ; r_list_foreach ( list , tv_usec , type )  { if ( (
            // argReg >= vda_name ) || ! type || mask <= 0 ) { r_list_free (
            // vda_next ) ; r_list_free ( list ) ; r_list_free (
            // emitted_debug_locals ) ; return ; } p4 = r_uleb128 ( p4 , p4_end
            // - p4 , & param_type_idx ) ; // read uleb128p1 param_type_idx -= 1
            // ; size = getstr ( z2 , param_type_idx ) ; reg = argReg ; switch (
            // type [ 0 ] ) { case 'D' : case 'J' : argReg += 2 ; break ;
            // default : argReg += 1 ; break ; } if ( size ) { rs [ reg ] . size
            // = size ; rs [ reg ] . packets = type ; rs [ reg ] . signature =
            // NULL ; rs [ reg ] . startAddress = address ; rs [ reg ] .
            // notification = true ; } -- mask ; } if ( p4 <= 0 ) { return ; }
            // ut8 ops = * ( p4 ++ ) & 0xff ; while ( keep ) { switch ( ops ) {
            // case 0x0 : // DBG_END_SEQUENCE keep = false ; break ; case 0x1 :
            // // DBG_ADVANCE_PC { ut64 addr_diff ; p4 = r_uleb128 ( p4 , p4_end
            // - p4 , & addr_diff ) ; address += addr_diff ; } break ; case 0x2
            // : // DBG_ADVANCE_LINE { st64 line_diff = r_sleb128 ( & p4 ,
            // p4_end ) ; uid += line_diff ; } break ; case 0x3 : //
            // DBG_START_LOCAL { ut64 first ; ut64 from ; ut64 type_idx ; p4 =
            // r_uleb128 ( p4 , p4_end - p4 , & first ) ; p4 = r_uleb128 ( p4 ,
            // p4_end - p4 , & from ) ; from -= 1 ; p4 = r_uleb128 ( p4 , p4_end
            // - p4 , & type_idx ) ; type_idx -= 1 ; if ( first >= vda_name ) {
            // r_list_free ( vda_next ) ; r_list_free ( list ) ; return ; } //
            // Emit what was previously there, if anything // emitLocalCbIfLive
            // if ( rs [ first ] . notification ) { struct dex_debug_local_t *
            // local = malloc ( sizeof ( struct dex_debug_local_t ) ) ; if ( !
            // local ) { keep = false ; break ; } local -> size = rs [ first ] .
            // size ; local -> packets = rs [ first ] . packets ; local ->
            // startAddress = rs [ first ] . startAddress ; local -> signature =
            // rs [ first ] . signature ; local -> notification = true ; local
            // -> reg = first ; local -> endAddress = address ; r_list_append (
            // emitted_debug_locals , local ) ; } rs [ first ] . size = getstr (
            // z2 , from ) ; rs [ first ] . packets = dex_type_descriptor ( z2 ,
            // type_idx ) ; rs [ first ] . startAddress = address ; rs [ first ]
            // . signature = NULL ; rs [ first ] . notification = true ;
            // //eprintf("DBG_START_LOCAL %x %x %x\n", register_num, name_idx,
            // type_idx); } break ; case 0x4 : //DBG_START_LOCAL_EXTENDED { ut64
            // first ; ut64 from ; ut64 type_idx ; ut64 sig_idx ; p4 = r_uleb128
            // ( p4 , p4_end - p4 , & first ) ; p4 = r_uleb128 ( p4 , p4_end -
            // p4 , & from ) ; from -= 1 ; p4 = r_uleb128 ( p4 , p4_end - p4 , &
            // type_idx ) ; type_idx -= 1 ; p4 = r_uleb128 ( p4 , p4_end - p4 ,
            // & sig_idx ) ; sig_idx -= 1 ; if ( first >= vda_name ) {
            // r_list_free ( vda_next ) ; r_list_free ( list ) ; return ; } //
            // Emit what was previously there, if anything // emitLocalCbIfLive
            // if ( rs [ first ] . notification ) { struct dex_debug_local_t *
            // local = malloc ( sizeof ( struct dex_debug_local_t ) ) ; if ( !
            // local ) { keep = false ; break ; } local -> size = rs [ first ] .
            // size ; local -> packets = rs [ first ] . packets ; local ->
            // startAddress = rs [ first ] . startAddress ; local -> signature =
            // rs [ first ] . signature ; local -> notification = true ; local
            // -> reg = first ; local -> endAddress = address ; r_list_append (
            // emitted_debug_locals , local ) ; } rs [ first ] . size = getstr (
            // z2 , from ) ; rs [ first ] . packets = dex_type_descriptor ( z2 ,
            // type_idx ) ; rs [ first ] . startAddress = address ; rs [ first ]
            // . signature = getstr ( z2 , sig_idx ) ; rs [ first ] .
            // notification = true ; } break ; case 0x5 : // DBG_END_LOCAL {
            // ut64 first ; p4 = r_uleb128 ( p4 , p4_end - p4 , & first ) ; //
            // emitLocalCbIfLive if ( rs [ first ] . notification ) { struct
            // dex_debug_local_t * local = malloc ( sizeof ( struct
            // dex_debug_local_t ) ) ; if ( ! local ) { keep = false ; break ; }
            // local -> size = rs [ first ] . size ; local -> packets = rs [
            // first ] . packets ; local -> startAddress = rs [ first ] .
            // startAddress ; local -> signature = rs [ first ] . signature ;
            // local -> notification = true ; local -> reg = first ; local ->
            // endAddress = address ; r_list_append ( emitted_debug_locals ,
            // local ) ; } rs [ first ] . notification = false ; } break ; case
            // 0x6 : // DBG_RESTART_LOCAL { ut64 first ; p4 = r_uleb128 ( p4 ,
            // p4_end - p4 , & first ) ; if ( ! rs [ first ] . notification ) {
            // rs [ first ] . startAddress = address ; rs [ first ] .
            // notification = true ; } } break ; case 0x7 :
            // //DBG_SET_PROLOGUE_END break ; case 0x8 :
            // //DBG_SET_PROLOGUE_BEGIN break ; case 0x9 : { p4 = r_uleb128 ( p4
            // , p4_end - p4 , & code ) ; code -- ; } break ; default : { int
            // resno = ops - 0x0a ; address += ( resno / 15 ) ; uid += -4 + (
            // resno % 15 ) ; struct dex_debug_position_t * position = malloc (
            // sizeof ( struct dex_debug_position_t ) ) ; if ( ! position ) {
            // keep = false ; break ; } position -> code = code ; position ->
            // address = address ; position -> uid = uid ; r_list_append (
            // vda_next , position ) ; } break ; } ops = * ( p4 ++ ) & 0xff ; }
            // if ( ! binfile -> sdb_addrinfo ) { binfile -> sdb_addrinfo =
            // sdb_new0 ( ) ; } char * fileline ; char offset [ 64 ] ; char * uc
            // ; RListIter * iter1 ; struct dex_debug_position_t * pos ;
            // r_list_foreach ( vda_next , iter1 , pos )  { fileline =
            // r_str_newf ( "%s|%" PFMT64d , getstr ( z2 , pos -> code ) , pos
            // -> uid ) ; uc = sdb_itoa ( pos -> address + paddr , offset , 16 )
            // ; sdb_set ( binfile -> sdb_addrinfo , uc , fileline , 0 ) ;
            // sdb_set ( binfile -> sdb_addrinfo , fileline , uc , 0 ) ; } if (
            // ! dexdump ) { r_list_free ( vda_next ) ; r_list_free (
            // emitted_debug_locals ) ; r_list_free ( list ) ; return ; }
            // RListIter * scale ; struct dex_debug_position_t * position ; sign
            // -> cb_printf ( "      positions     :\n" ) ; r_list_foreach (
            // vda_next , scale , position )  { sign -> cb_printf ( " 0x%04llx
            // line=%llu\n" , position -> address , position -> uid ) ; } sign
            // -> cb_printf ( "      locals        :\n" ) ; RListIter * sc ;
            // struct dex_debug_local_t * local ; r_list_foreach (
            // emitted_debug_locals , sc , local )  { if ( local -> signature )
            // { sign -> cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s %s\n"
            // , local -> startAddress , local -> endAddress , local -> reg ,
            // local -> size , local -> packets , local -> signature ) ; } else
            // { sign -> cb_printf ( "        0x%04x - 0x%04x reg=%d %s %s\n" ,
            // local -> startAddress , local -> endAddress , local -> reg ,
            // local -> size , local -> packets ) ; } } for ( reg = 0 ; reg <
            // vda_name ; reg ++ ) { if ( rs [ reg ] . notification ) { if ( rs
            // [ reg ] . signature ) { sign -> cb_printf ( "        0x%04x -
            // 0x%04x reg=%d %s %s " "%s\n" , rs [ reg ] . startAddress , runes
            // , reg , rs [ reg ] . size , rs [ reg ] . packets , rs [ reg ] .
            // signature ) ; } else { sign -> cb_printf ( "        0x%04x -
            // 0x%04x reg=%d %s %s" "\n" , rs [ reg ] . startAddress , runes ,
            // reg , rs [ reg ] . size , rs [ reg ] . packets ) ; } } }
            // r_list_free ( vda_next ) ; r_list_free ( emitted_debug_locals ) ;
            // r_list_free ( list ) ; }