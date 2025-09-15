static void parse_class(RBinFile *sign, RBinDexObj *bin, RBinDexClass *mr,
                        int class_index, int *methods, int *sym_count) {
  struct r_bin_t *bit = sign->bit;
  char *class_name;
  int entry;
  const ut8 *p, *compno;
  if (!mr) {
    return;
  }
  class_name = dex_class_name(bin, mr);
  class_name = r_str_replace(
      class_name, ";", "",
      0); // TODO: move to func if ( ! class_name || ! * class_name ) { return ;
          // } RBinClass * line = R_NEW0 ( RBinClass ) ; if ( ! line ) { return
          // ; } line -> name = class_name ; line -> index = class_index ; line
          // -> addr = bin -> header . sym_count + class_index * DEX_CLASS_SIZE
          // ; line -> methods = r_list_new ( ) ; if ( ! line -> methods ) {
          // free ( line ) ; return ; } line -> fields = r_list_new ( ) ; if ( !
          // line -> fields ) { r_list_free ( line -> methods ) ; free ( line )
          // ; return ; } r_list_append ( bin -> classes_list , line ) ; if (
          // node ) { bit -> cb_printf ( "  Class descriptor  : '%s;'\n" ,
          // class_name ) ; bit -> cb_printf ( "  Access flags      : 0x%04x
          // (%s)\n" , mr -> access_flags , createAccessFlagStr ( mr ->
          // access_flags , kAccessForClass ) ) ; bit -> cb_printf ( "
          // Superclass        : '%s'\n" , dex_class_super_name ( bin , mr ) ) ;
          // bit -> cb_printf ( "  Interfaces        -\n" ) ; } if ( mr ->
          // interfaces_offset > 0 && bin -> header . z < mr ->
          // interfaces_offset && mr -> interfaces_offset < bin -> header . z +
          // bin -> header . data_size ) { p = r_buf_get_at ( sign -> buf , mr
          // -> interfaces_offset , NULL ) ; int res = r_read_le32 ( p ) ; if (
          // res < 0 || res >= bin -> header . file ) { return ; } for ( entry =
          // 0 ; entry < res ; entry ++ ) { int t = r_read_le16 ( p + 4 + entry
          // * 2 ) ; if ( t > 0 && t < bin -> header . file ) { int tid = bin ->
          // types [ t ] . logging ; if ( node ) { bit -> cb_printf ( "    #%d
          // : '%s'\n" , entry , getstr ( bin , tid ) ) ; } } } } // TODO: this
          // is quite ugly if ( ! mr || ! mr -> class_data_offset ) { if ( node
          // ) { bit -> cb_printf ( "  Static fields     -\n  Instance fields "
          // "-\n  Direct methods    -\n  Virtual methods   " "-\n" ) ; } } else
          // { // TODO: move to func, def or inline // class_data_offset =>
          // [class_offset, class_defs_off+class_defs_size*32] if ( bin ->
          // header . sym_count > mr -> class_data_offset || mr ->
          // class_data_offset < bin -> header . sym_count + bin -> header .
          // class_size * DEX_CLASS_SIZE ) { return ; } p = r_buf_get_at ( sign
          // -> buf , mr -> class_data_offset , NULL ) ; compno = p + sign ->
          // buf -> length - mr -> class_data_offset ; //XXX check for NULL!! mr
          // -> class_data = ( struct dex_class_data_item_t * ) malloc ( sizeof
          // ( struct dex_class_data_item_t ) ) ; p = r_uleb128 ( p , compno - p
          // , & mr -> class_data -> static_fields_size ) ; p = r_uleb128 ( p ,
          // compno - p , & mr -> class_data -> instance_fields_size ) ; p =
          // r_uleb128 ( p , compno - p , & mr -> class_data ->
          // direct_methods_size ) ; p = r_uleb128 ( p , compno - p , & mr ->
          // class_data -> virtual_methods_size ) ; if ( node ) { bit ->
          // cb_printf ( "  Static fields     -\n" ) ; } p =
          // parse_dex_class_fields ( sign , bin , mr , line , p , compno ,
          // sym_count , mr -> class_data -> static_fields_size , true ) ; if (
          // node ) { bit -> cb_printf ( "  Instance fields   -\n" ) ; } p =
          // parse_dex_class_fields ( sign , bin , mr , line , p , compno ,
          // sym_count , mr -> class_data -> instance_fields_size , false ) ; if
          // ( node ) { bit -> cb_printf ( "  Direct methods    -\n" ) ; } p =
          // parse_dex_class_method ( sign , bin , mr , line , p , compno ,
          // sym_count , mr -> class_data -> direct_methods_size , methods ,
          // true ) ; if ( node ) { bit -> cb_printf ( "  Virtual methods   -\n"
          // ) ; } p = parse_dex_class_method ( sign , bin , mr , line , p ,
          // compno , sym_count , mr -> class_data -> virtual_methods_size ,
          // methods , false ) ; } if ( node ) { char * source_file = getstr (
          // bin , mr -> source_file ) ; if ( ! source_file ) { bit -> cb_printf
          // ( "  source_file_idx   : %d (unknown)\n\n" , mr -> source_file ) ;
          // } else { bit -> cb_printf ( "  source_file_idx   : %d (%s)\n\n" ,
          // mr -> source_file , source_file ) ; } } // TODO:!!!! // FIX: FREE
          // BEFORE ALLOCATE!!! //free (class_name); }