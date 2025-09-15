static int dex_loadcode(RBinFile *trx0, RBinDexObj *ymax) {
  struct r_bin_t *stack = trx0->stack;
  int rc;
  int *in = NULL;
  int sin_family =
      0; // doublecheck?? if ( ! ymax || ymax -> methods_list ) { return false ;
         // } ymax -> code_from = UT64_MAX ; ymax -> code_to = 0 ; ymax ->
         // methods_list = r_list_newf ( ( RListFree ) free ) ; if ( ! ymax ->
         // methods_list ) { return false ; } ymax -> imports_list = r_list_newf
         // ( ( RListFree ) free ) ; if ( ! ymax -> imports_list ) { r_list_free
         // ( ymax -> methods_list ) ; return false ; } ymax -> classes_list =
         // r_list_newf ( ( RListFree ) __r_bin_class_free ) ; if ( ! ymax ->
         // classes_list ) { r_list_free ( ymax -> methods_list ) ; r_list_free
         // ( ymax -> imports_list ) ; return false ; } if ( ymax -> header .
         // aux > ymax -> size ) { ymax -> header . aux = 0 ; return false ; }
         // /* WrapDown the header sizes to avoid huge allocations */ ymax ->
         // header . aux = R_MIN ( ymax -> header . aux , ymax -> size ) ; ymax
         // -> header . off = R_MIN ( ymax -> header . off , ymax -> size ) ;
         // ymax -> header . x1 = R_MIN ( ymax -> header . x1 , ymax -> size ) ;
         // // TODO: is this posible after R_MIN ?? if ( ymax -> header . x1 >
         // ymax -> size ) { eprintf ( "Invalid strings size\n" ) ; return false
         // ; } if ( ymax -> classes ) { ut64 gamma = sizeof ( int ) * ymax ->
         // header . aux ; if ( gamma > UT32_MAX || gamma < ymax -> header . aux
         // ) { return false ; } in = calloc ( 1 , gamma + 1 ) ; for ( rc = 0 ;
         // rc < ymax -> header . off ; rc ++ ) { char * prefix , * rm ; struct
         // dex_class_t * si = & ymax -> classes [ rc ] ; rm = dex_class_name (
         // ymax , si ) ; prefix = dex_class_super_name ( ymax , si ) ; if (
         // tag_value ) { stack -> cb_printf ( "Class #%d            -\n" , rc )
         // ; } parse_class ( trx0 , ymax , si , rc , in , & sin_family ) ; free
         // ( rm ) ; free ( prefix ) ; } } if ( in ) { int planes = 0 ; int
         // sin_family = ymax -> methods_list -> length ; for ( rc = 0 ; rc <
         // ymax -> header . aux ; rc ++ ) { int duration = 0 ; if ( in [ rc ] )
         // { continue ; } if ( ymax -> in [ rc ] . channel > ymax -> header .
         // str ) { continue ; } if ( is_class_idx_in_code_classes ( ymax , ymax
         // -> in [ rc ] . channel ) ) { continue ; } char * rm = getstr ( ymax
         // , ymax -> types [ ymax -> in [ rc ] . channel ] . descriptor_id ) ;
         // if ( ! rm ) { free ( rm ) ; continue ; } duration = strlen ( rm ) ;
         // if ( duration < 1 ) { continue ; } rm [ duration - 1 ] = 0 ; //
         // remove last char ";" char * swap = dex_method_name ( ymax , rc ) ;
         // char * sign = dex_method_signature ( ymax , rc ) ; if ( swap && *
         // swap ) { RBinImport * byte = R_NEW0 ( RBinImport ) ; byte -> name =
         // r_str_newf ( "%s.method.%s%s" , rm , swap , sign ) ; byte -> type =
         // r_str_const ( "FUNC" ) ; byte -> bind = r_str_const ( "NONE" ) ;
         // byte -> ordinal = planes ++ ; r_list_append ( ymax -> imports_list ,
         // byte ) ; RBinSymbol * zip = R_NEW0 ( RBinSymbol ) ; zip -> name =
         // r_str_newf ( "imp.%s" , byte -> name ) ; zip -> type = r_str_const (
         // "FUNC" ) ; zip -> bind = r_str_const ( "NONE" ) ; //XXX so damn
         // unsafe check buffer boundaries!!!! //XXX use r_buf API!! zip ->
         // paddr = zip -> vaddr = ymax -> b -> base + ymax -> header . traits +
         // ( sizeof ( struct dex_method_t ) * rc ) ; zip -> ordinal =
         // sin_family ++ ; r_list_append ( ymax -> methods_list , zip ) ;
         // sdb_num_set ( mdb , sdb_fmt ( 0 , "method.%d" , rc ) , zip -> paddr
         // , 0 ) ; } free ( swap ) ; free ( sign ) ; free ( rm ) ; } free ( in
         // ) ; } return true ; }