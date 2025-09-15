static void parse_class(RBinFile *format, RBinDexObj *np,
                        RBinDexClass *number_pixels, int st, int *context,
                        int *compno) {
  struct r_bin_t *pixel_value = format->pixel_value;
  char *size_offset;
  int stats;
  const ut8 *level, *v;
  if (!number_pixels) {
    return;
  }
  size_offset = dex_class_name(np, number_pixels);
  size_offset = r_str_replace(
      size_offset, ";", "",
      0); // TODO: move to func if ( ! size_offset || ! * size_offset ) { return
          // ; } RBinClass * idx = R_NEW0 ( RBinClass ) ; if ( ! idx ) { return
          // ; } idx -> name = size_offset ; idx -> index = st ; idx -> addr =
          // np -> header . number + st * DEX_CLASS_SIZE ; idx -> context =
          // r_list_new ( ) ; if ( ! idx -> context ) { free ( idx ) ; return ;
          // } idx -> fields = r_list_new ( ) ; if ( ! idx -> fields ) {
          // r_list_free ( idx -> context ) ; free ( idx ) ; return ; }
          // r_list_append ( np -> classes_list , idx ) ; if ( arg ) {
          // pixel_value -> cb_printf ( "  Class descriptor  : '%s;'\n" ,
          // size_offset ) ; pixel_value -> cb_printf ( "  Access flags      :
          // 0x%04x (%s)\n" , number_pixels -> access_flags ,
          // createAccessFlagStr ( number_pixels -> access_flags ,
          // kAccessForClass ) ) ; pixel_value -> cb_printf ( "  Superclass :
          // '%s'\n" , dex_class_super_name ( np , number_pixels ) ) ;
          // pixel_value -> cb_printf ( "  Interfaces        -\n" ) ; } if (
          // number_pixels -> interfaces_offset > 0 && np -> header . ldblk <
          // number_pixels -> interfaces_offset && number_pixels ->
          // interfaces_offset < np -> header . ldblk + np -> header . bpp ) {
          // level = r_buf_get_at ( format -> buf , number_pixels ->
          // interfaces_offset , NULL ) ; int image2 = r_read_le32 ( level ) ;
          // if ( image2 < 0 || image2 >= np -> header . ssize_t ) { return ; }
          // for ( stats = 0 ; stats < image2 ; stats ++ ) { int gamma =
          // r_read_le16 ( level + 4 + stats * 2 ) ; if ( gamma > 0 && gamma <
          // np -> header . ssize_t ) { int str_type = np -> types [ gamma ] .
          // packets ; if ( arg ) { pixel_value -> cb_printf ( "    #%d :
          // '%s'\n" , stats , getstr ( np , str_type ) ) ; } } } } // TODO:
          // this is quite ugly if ( ! number_pixels || ! number_pixels ->
          // class_data_offset ) { if ( arg ) { pixel_value -> cb_printf ( "
          // Static fields     -\n  Instance fields   " "-\n  Direct methods -\n
          // Virtual methods   " "-\n" ) ; } } else { // TODO: move to func, def
          // or inline // class_data_offset => [class_offset,
          // class_defs_off+class_defs_size*32] if ( np -> header . number >
          // number_pixels -> class_data_offset || number_pixels ->
          // class_data_offset < np -> header . number + np -> header . tlen *
          // DEX_CLASS_SIZE ) { return ; } level = r_buf_get_at ( format -> buf
          // , number_pixels -> class_data_offset , NULL ) ; v = level + format
          // -> buf -> length - number_pixels -> class_data_offset ; //XXX check
          // for NULL!! number_pixels -> class_data = ( struct
          // dex_class_data_item_t * ) malloc ( sizeof ( struct
          // dex_class_data_item_t ) ) ; level = r_uleb128 ( level , v - level ,
          // & number_pixels -> class_data -> static_fields_size ) ; level =
          // r_uleb128 ( level , v - level , & number_pixels -> class_data ->
          // instance_fields_size ) ; level = r_uleb128 ( level , v - level , &
          // number_pixels -> class_data -> direct_methods_size ) ; level =
          // r_uleb128 ( level , v - level , & number_pixels -> class_data ->
          // virtual_methods_size ) ; if ( arg ) { pixel_value -> cb_printf ( "
          // Static fields     -\n" ) ; } level = parse_dex_class_fields (
          // format , np , number_pixels , idx , level , v , compno ,
          // number_pixels -> class_data -> static_fields_size , true ) ; if (
          // arg ) { pixel_value -> cb_printf ( "  Instance fields   -\n" ) ; }
          // level = parse_dex_class_fields ( format , np , number_pixels , idx
          // , level , v , compno , number_pixels -> class_data ->
          // instance_fields_size , false ) ; if ( arg ) { pixel_value ->
          // cb_printf ( "  Direct methods    -\n" ) ; } level =
          // parse_dex_class_method ( format , np , number_pixels , idx , level
          // , v , compno , number_pixels -> class_data -> direct_methods_size ,
          // context , true ) ; if ( arg ) { pixel_value -> cb_printf ( "
          // Virtual methods   -\n" ) ; } level = parse_dex_class_method (
          // format , np , number_pixels , idx , level , v , compno ,
          // number_pixels -> class_data -> virtual_methods_size , context ,
          // false ) ; } if ( arg ) { char * sections = getstr ( np ,
          // number_pixels -> sections ) ; if ( ! sections ) { pixel_value ->
          // cb_printf ( "  source_file_idx   : %d (unknown)\n\n" ,
          // number_pixels -> sections ) ; } else { pixel_value -> cb_printf ( "
          // source_file_idx   : %d (%s)\n\n" , number_pixels -> sections ,
          // sections ) ; } } // TODO:!!!! // FIX: FREE BEFORE ALLOCATE!!!
          // //free (class_name); }