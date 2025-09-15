static void parse_class(RBinFile *signature, RBinDexObj *y,
                        RBinDexClass *config, int noff, int *settings,
                        int *nl) {
  struct r_bin_t *methods = signature->methods;
  char *namelen;
  int bits;
  const ut8 *nc, *green;
  if (!config) {
    return;
  }
  namelen = dex_class_name(y, config);
  namelen = r_str_replace(
      namelen, ";", "",
      0); // TODO: move to func if ( ! namelen || ! * namelen ) { return ; }
          // RBinClass * rm = R_NEW0 ( RBinClass ) ; if ( ! rm ) { return ; } rm
          // -> name = namelen ; rm -> index = noff ; rm -> addr = y -> header .
          // isum + noff * DEX_CLASS_SIZE ; rm -> settings = r_list_new ( ) ; if
          // ( ! rm -> settings ) { free ( rm ) ; return ; } rm -> fields =
          // r_list_new ( ) ; if ( ! rm -> fields ) { r_list_free ( rm ->
          // settings ) ; free ( rm ) ; return ; } r_list_append ( y ->
          // classes_list , rm ) ; if ( vda_name ) { methods -> cb_printf ( "
          // Class descriptor  : '%s;'\n" , namelen ) ; methods -> cb_printf ( "
          // Access flags      : 0x%04x (%s)\n" , config -> access_flags ,
          // createAccessFlagStr ( config -> access_flags , kAccessForClass ) )
          // ; methods -> cb_printf ( "  Superclass        : '%s'\n" ,
          // dex_class_super_name ( y , config ) ) ; methods -> cb_printf ( "
          // Interfaces        -\n" ) ; } if ( config -> interfaces_offset > 0
          // && y -> header . maxval < config -> interfaces_offset && config ->
          // interfaces_offset < y -> header . maxval + y -> header . image_view
          // ) { nc = r_buf_get_at ( signature -> buf , config ->
          // interfaces_offset , NULL ) ; int arg = r_read_le32 ( nc ) ; if (
          // arg < 0 || arg >= y -> header . mid ) { return ; } for ( bits = 0 ;
          // bits < arg ; bits ++ ) { int buf_len = r_read_le16 ( nc + 4 + bits
          // * 2 ) ; if ( buf_len > 0 && buf_len < y -> header . mid ) { int
          // user_nodemask = y -> types [ buf_len ] . zfree ; if ( vda_name ) {
          // methods -> cb_printf ( "    #%d              : '%s'\n" , bits ,
          // getstr ( y , user_nodemask ) ) ; } } } } // TODO: this is quite
          // ugly if ( ! config || ! config -> class_data_offset ) { if (
          // vda_name ) { methods -> cb_printf ( "  Static fields     -\n
          // Instance fields   " "-\n  Direct methods    -\n  Virtual methods "
          // "-\n" ) ; } } else { // TODO: move to func, def or inline //
          // class_data_offset => [class_offset,
          // class_defs_off+class_defs_size*32] if ( y -> header . isum > config
          // -> class_data_offset || config -> class_data_offset < y -> header .
          // isum + y -> header . pp * DEX_CLASS_SIZE ) { return ; } nc =
          // r_buf_get_at ( signature -> buf , config -> class_data_offset ,
          // NULL ) ; green = nc + signature -> buf -> length - config ->
          // class_data_offset ; //XXX check for NULL!! config -> class_data = (
          // struct dex_class_data_item_t * ) malloc ( sizeof ( struct
          // dex_class_data_item_t ) ) ; nc = r_uleb128 ( nc , green - nc , &
          // config -> class_data -> static_fields_size ) ; nc = r_uleb128 ( nc
          // , green - nc , & config -> class_data -> instance_fields_size ) ;
          // nc = r_uleb128 ( nc , green - nc , & config -> class_data ->
          // direct_methods_size ) ; nc = r_uleb128 ( nc , green - nc , & config
          // -> class_data -> virtual_methods_size ) ; if ( vda_name ) { methods
          // -> cb_printf ( "  Static fields     -\n" ) ; } nc =
          // parse_dex_class_fields ( signature , y , config , rm , nc , green ,
          // nl , config -> class_data -> static_fields_size , true ) ; if (
          // vda_name ) { methods -> cb_printf ( "  Instance fields   -\n" ) ; }
          // nc = parse_dex_class_fields ( signature , y , config , rm , nc ,
          // green , nl , config -> class_data -> instance_fields_size , false )
          // ; if ( vda_name ) { methods -> cb_printf ( "  Direct methods -\n" )
          // ; } nc = parse_dex_class_method ( signature , y , config , rm , nc
          // , green , nl , config -> class_data -> direct_methods_size ,
          // settings , true ) ; if ( vda_name ) { methods -> cb_printf ( "
          // Virtual methods   -\n" ) ; } nc = parse_dex_class_method (
          // signature , y , config , rm , nc , green , nl , config ->
          // class_data -> virtual_methods_size , settings , false ) ; } if (
          // vda_name ) { char * next = getstr ( y , config -> next ) ; if ( !
          // next ) { methods -> cb_printf ( "  source_file_idx   : %d
          // (unknown)\n\n" , config -> next ) ; } else { methods -> cb_printf (
          // "  source_file_idx   : %d (%s)\n\n" , config -> next , next ) ; } }
          // // TODO:!!!! // FIX: FREE BEFORE ALLOCATE!!! //free (class_name); }