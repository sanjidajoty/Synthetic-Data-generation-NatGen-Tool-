static int dex_loadcode(RBinFile *v, RBinDexObj *ptr) {
  struct r_bin_t *tc = v->tc;
  int mrb;
  int *image = NULL;
  int try0 =
      0; // doublecheck?? if ( ! ptr || ptr -> methods_list ) { return false ; }
         // ptr -> code_from = UT64_MAX ; ptr -> code_to = 0 ; ptr ->
         // methods_list = r_list_newf ( ( RListFree ) free ) ; if ( ! ptr ->
         // methods_list ) { return false ; } ptr -> imports_list = r_list_newf
         // ( ( RListFree ) free ) ; if ( ! ptr -> imports_list ) { r_list_free
         // ( ptr -> methods_list ) ; return false ; } ptr -> classes_list =
         // r_list_newf ( ( RListFree ) __r_bin_class_free ) ; if ( ! ptr ->
         // classes_list ) { r_list_free ( ptr -> methods_list ) ; r_list_free (
         // ptr -> imports_list ) ; return false ; } if ( ptr -> header . st >
         // ptr -> size ) { ptr -> header . st = 0 ; return false ; } /*
         // WrapDown the header sizes to avoid huge allocations */ ptr -> header
         // . st = R_MIN ( ptr -> header . st , ptr -> size ) ; ptr -> header .
         // env = R_MIN ( ptr -> header . env , ptr -> size ) ; ptr -> header .
         // ldblk = R_MIN ( ptr -> header . ldblk , ptr -> size ) ; // TODO: is
         // this posible after R_MIN ?? if ( ptr -> header . ldblk > ptr -> size
         // ) { eprintf ( "Invalid strings size\n" ) ; return false ; } if ( ptr
         // -> classes ) { ut64 row = sizeof ( int ) * ptr -> header . st ; if (
         // row > UT32_MAX || row < ptr -> header . st ) { return false ; }
         // image = calloc ( 1 , row + 1 ) ; for ( mrb = 0 ; mrb < ptr -> header
         // . env ; mrb ++ ) { char * bus , * tiff ; struct dex_class_t * in = &
         // ptr -> classes [ mrb ] ; tiff = dex_class_name ( ptr , in ) ; bus =
         // dex_class_super_name ( ptr , in ) ; if ( pixels ) { tc -> cb_printf
         // ( "Class #%d            -\n" , mrb ) ; } parse_class ( v , ptr , in
         // , mrb , image , & try0 ) ; free ( tiff ) ; free ( bus ) ; } } if (
         // image ) { int ret = 0 ; int try0 = ptr -> methods_list -> length ;
         // for ( mrb = 0 ; mrb < ptr -> header . st ; mrb ++ ) { int clone_info
         // = 0 ; if ( image [ mrb ] ) { continue ; } if ( ptr -> image [ mrb ]
         // . sock > ptr -> header . opacity - 1 ) { continue ; } if (
         // is_class_idx_in_code_classes ( ptr , ptr -> image [ mrb ] . sock ) )
         // { continue ; } char * tiff = getstr ( ptr , ptr -> types [ ptr ->
         // image [ mrb ] . sock ] . descriptor_id ) ; if ( ! tiff ) { free (
         // tiff ) ; continue ; } clone_info = strlen ( tiff ) ; if ( clone_info
         // < 1 ) { continue ; } tiff [ clone_info - 1 ] = 0 ; // remove last
         // char ";" char * exception = dex_method_name ( ptr , mrb ) ; char *
         // subtype = dex_method_signature ( ptr , mrb ) ; if ( exception && *
         // exception ) { RBinImport * stream = R_NEW0 ( RBinImport ) ; stream
         // -> name = r_str_newf ( "%s.method.%s%s" , tiff , exception , subtype
         // ) ; stream -> type = r_str_const ( "FUNC" ) ; stream -> bind =
         // r_str_const ( "NONE" ) ; stream -> ordinal = ret ++ ; r_list_append
         // ( ptr -> imports_list , stream ) ; RBinSymbol * palette = R_NEW0 (
         // RBinSymbol ) ; palette -> name = r_str_newf ( "imp.%s" , stream ->
         // name ) ; palette -> type = r_str_const ( "FUNC" ) ; palette -> bind
         // = r_str_const ( "NONE" ) ; //XXX so damn unsafe check buffer
         // boundaries!!!! //XXX use r_buf API!! palette -> paddr = palette ->
         // vaddr = ptr -> b -> base + ptr -> header . substrs + ( sizeof (
         // struct dex_method_t ) * mrb ) ; palette -> ordinal = try0 ++ ;
         // r_list_append ( ptr -> methods_list , palette ) ; sdb_num_set ( mdb
         // , sdb_fmt ( 0 , "method.%d" , mrb ) , palette -> paddr , 0 ) ; }
         // free ( exception ) ; free ( subtype ) ; free ( tiff ) ; } free (
         // image ) ; } return true ; }