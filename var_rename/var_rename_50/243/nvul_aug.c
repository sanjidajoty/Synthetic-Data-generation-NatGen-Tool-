static int dex_loadcode(RBinFile *arch, RBinDexObj *s) {
  struct r_bin_t *vda_name = arch->vda_name;
  int row;
  int *methods = NULL;
  int gamma =
      0; // doublecheck?? if ( ! s || s -> methods_list ) { return false ; } s
         // -> code_from = UT64_MAX ; s -> code_to = 0 ; s -> methods_list =
         // r_list_newf ( ( RListFree ) free ) ; if ( ! s -> methods_list ) {
         // return false ; } s -> imports_list = r_list_newf ( ( RListFree )
         // free ) ; if ( ! s -> imports_list ) { r_list_free ( s ->
         // methods_list ) ; return false ; } s -> classes_list = r_list_newf (
         // ( RListFree ) __r_bin_class_free ) ; if ( ! s -> classes_list ) {
         // r_list_free ( s -> methods_list ) ; r_list_free ( s -> imports_list
         // ) ; return false ; } if ( s -> header . infile > s -> size ) { s ->
         // header . infile = 0 ; return false ; } /* WrapDown the header sizes
         // to avoid huge allocations */ s -> header . infile = R_MIN ( s ->
         // header . infile , s -> size ) ; s -> header . size_offset = R_MIN (
         // s -> header . size_offset , s -> size ) ; s -> header . strings_size
         // = R_MIN ( s -> header . strings_size , s -> size ) ; // TODO: is
         // this posible after R_MIN ?? if ( s -> header . strings_size > s ->
         // size ) { eprintf ( "Invalid strings size\n" ) ; return false ; } if
         // ( s -> classes ) { ut64 iov_base = sizeof ( int ) * s -> header .
         // infile ; if ( iov_base > UT32_MAX || iov_base < s -> header . infile
         // ) { return false ; } methods = calloc ( 1 , iov_base + 1 ) ; for (
         // row = 0 ; row < s -> header . size_offset ; row ++ ) { char * af , *
         // class_name ; struct dex_class_t * c = & s -> classes [ row ] ;
         // class_name = dex_class_name ( s , c ) ; af = dex_class_super_name (
         // s , c ) ; if ( header ) { vda_name -> cb_printf ( "Class #%d -\n" ,
         // row ) ; } parse_class ( arch , s , c , row , methods , & gamma ) ;
         // free ( class_name ) ; free ( af ) ; } } if ( methods ) { int
         // import_count = 0 ; int gamma = s -> methods_list -> length ; for (
         // row = 0 ; row < s -> header . infile ; row ++ ) { int len = 0 ; if (
         // methods [ row ] ) { continue ; } if ( s -> methods [ row ] .
         // class_id > s -> header . types_size ) { continue ; } if (
         // is_class_idx_in_code_classes ( s , s -> methods [ row ] . class_id )
         // ) { continue ; } char * class_name = getstr ( s , s -> types [ s ->
         // methods [ row ] . class_id ] . descriptor_id ) ; if ( ! class_name )
         // { free ( class_name ) ; continue ; } len = strlen ( class_name ) ;
         // if ( len < 1 ) { continue ; } class_name [ len - 1 ] = 0 ; // remove
         // last char ";" char * method_name = dex_method_name ( s , row ) ;
         // char * ret = dex_method_signature ( s , row ) ; if ( method_name &&
         // * method_name ) { RBinImport * ss = R_NEW0 ( RBinImport ) ; ss ->
         // name = r_str_newf ( "%s.method.%s%s" , class_name , method_name ,
         // ret ) ; ss -> type = r_str_const ( "FUNC" ) ; ss -> bind =
         // r_str_const ( "NONE" ) ; ss -> ordinal = import_count ++ ;
         // r_list_append ( s -> imports_list , ss ) ; RBinSymbol * status =
         // R_NEW0 ( RBinSymbol ) ; status -> name = r_str_newf ( "imp.%s" , ss
         // -> name ) ; status -> type = r_str_const ( "FUNC" ) ; status -> bind
         // = r_str_const ( "NONE" ) ; //XXX so damn unsafe check buffer
         // boundaries!!!! //XXX use r_buf API!! status -> paddr = status ->
         // vaddr = s -> b -> base + s -> header . method_offset + ( sizeof (
         // struct dex_method_t ) * row ) ; status -> ordinal = gamma ++ ;
         // r_list_append ( s -> methods_list , status ) ; sdb_num_set ( mdb ,
         // sdb_fmt ( 0 , "method.%d" , row ) , status -> paddr , 0 ) ; } free (
         // method_name ) ; free ( ret ) ; free ( class_name ) ; } free (
         // methods ) ; } return true ; }