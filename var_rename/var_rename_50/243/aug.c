static int dex_loadcode(RBinFile *opaque, RBinDexObj *net) {
  struct r_bin_t *csum = opaque->csum;
  int i;
  int *methods = NULL;
  int prog =
      0; // doublecheck?? if ( ! net || net -> methods_list ) { return false ; }
         // net -> code_from = UT64_MAX ; net -> code_to = 0 ; net ->
         // methods_list = r_list_newf ( ( RListFree ) free ) ; if ( ! net ->
         // methods_list ) { return false ; } net -> imports_list = r_list_newf
         // ( ( RListFree ) free ) ; if ( ! net -> imports_list ) { r_list_free
         // ( net -> methods_list ) ; return false ; } net -> classes_list =
         // r_list_newf ( ( RListFree ) __r_bin_class_free ) ; if ( ! net ->
         // classes_list ) { r_list_free ( net -> methods_list ) ; r_list_free (
         // net -> imports_list ) ; return false ; } if ( net -> header .
         // method_size > net -> size ) { net -> header . method_size = 0 ;
         // return false ; } /* WrapDown the header sizes to avoid huge
         // allocations */ net -> header . method_size = R_MIN ( net -> header .
         // method_size , net -> size ) ; net -> header . class_size = R_MIN (
         // net -> header . class_size , net -> size ) ; net -> header . u =
         // R_MIN ( net -> header . u , net -> size ) ; // TODO: is this posible
         // after R_MIN ?? if ( net -> header . u > net -> size ) { eprintf (
         // "Invalid strings size\n" ) ; return false ; } if ( net -> classes )
         // { ut64 amount = sizeof ( int ) * net -> header . method_size ; if (
         // amount > UT32_MAX || amount < net -> header . method_size ) { return
         // false ; } methods = calloc ( 1 , amount + 1 ) ; for ( i = 0 ; i <
         // net -> header . class_size ; i ++ ) { char * cp , * s_len ; struct
         // dex_class_t * columns = & net -> classes [ i ] ; s_len =
         // dex_class_name ( net , columns ) ; cp = dex_class_super_name ( net ,
         // columns ) ; if ( dexdump ) { csum -> cb_printf ( "Class #%d -\n" , i
         // ) ; } parse_class ( opaque , net , columns , i , methods , & prog )
         // ; free ( s_len ) ; free ( cp ) ; } } if ( methods ) { int tc = 0 ;
         // int prog = net -> methods_list -> length ; for ( i = 0 ; i < net ->
         // header . method_size ; i ++ ) { int len = 0 ; if ( methods [ i ] ) {
         // continue ; } if ( net -> methods [ i ] . str > net -> header . scene
         // - 1 ) { continue ; } if ( is_class_idx_in_code_classes ( net , net
         // -> methods [ i ] . str ) ) { continue ; } char * s_len = getstr (
         // net , net -> types [ net -> methods [ i ] . str ] . descriptor_id )
         // ; if ( ! s_len ) { free ( s_len ) ; continue ; } len = strlen (
         // s_len ) ; if ( len < 1 ) { continue ; } s_len [ len - 1 ] = 0 ; //
         // remove last char ";" char * method_name = dex_method_name ( net , i
         // ) ; char * signature = dex_method_signature ( net , i ) ; if (
         // method_name && * method_name ) { RBinImport * imp = R_NEW0 (
         // RBinImport ) ; imp -> name = r_str_newf ( "%s.method.%s%s" , s_len ,
         // method_name , signature ) ; imp -> type = r_str_const ( "FUNC" ) ;
         // imp -> bind = r_str_const ( "NONE" ) ; imp -> ordinal = tc ++ ;
         // r_list_append ( net -> imports_list , imp ) ; RBinSymbol *
         // quantum_type = R_NEW0 ( RBinSymbol ) ; quantum_type -> name =
         // r_str_newf ( "imp.%s" , imp -> name ) ; quantum_type -> type =
         // r_str_const ( "FUNC" ) ; quantum_type -> bind = r_str_const ( "NONE"
         // ) ; //XXX so damn unsafe check buffer boundaries!!!! //XXX use r_buf
         // API!! quantum_type -> paddr = quantum_type -> vaddr = net -> b ->
         // base + net -> header . method_offset + ( sizeof ( struct
         // dex_method_t ) * i ) ; quantum_type -> ordinal = prog ++ ;
         // r_list_append ( net -> methods_list , quantum_type ) ; sdb_num_set (
         // mdb , sdb_fmt ( 0 , "method.%d" , i ) , quantum_type -> paddr , 0 )
         // ; } free ( method_name ) ; free ( signature ) ; free ( s_len ) ; }
         // free ( methods ) ; } return true ; }