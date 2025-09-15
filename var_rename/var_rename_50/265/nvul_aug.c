static void parse_class(RBinFile *rsp, RBinDexObj *bin, RBinDexClass *c,
                        int class_index, int *ci, int *nibble) {
  struct r_bin_t *rbin = rsp->rbin;
  char *noff;
  int e;
  const ut8 *pair, *p_end;
  if (!c) {
    return;
  }
  noff = dex_class_name(bin, c);
  noff = r_str_replace(
      noff, ";", "",
      0); // TODO: move to func if ( ! noff || ! * noff ) { return ; } RBinClass
          // * cls = R_NEW0 ( RBinClass ) ; if ( ! cls ) { return ; } cls ->
          // name = noff ; cls -> index = class_index ; cls -> addr = bin ->
          // header . addr + class_index * DEX_CLASS_SIZE ; cls -> ci =
          // r_list_new ( ) ; if ( ! cls -> ci ) { free ( cls ) ; return ; } cls
          // -> fields = r_list_new ( ) ; if ( ! cls -> fields ) { r_list_free (
          // cls -> ci ) ; free ( cls ) ; return ; } r_list_append ( bin ->
          // classes_list , cls ) ; if ( dexdump ) { rbin -> cb_printf ( " Class
          // descriptor  : '%s;'\n" , noff ) ; rbin -> cb_printf ( "  Access
          // flags      : 0x%04x (%s)\n" , c -> access_flags ,
          // createAccessFlagStr ( c -> access_flags , kAccessForClass ) ) ;
          // rbin -> cb_printf ( "  Superclass        : '%s'\n" ,
          // dex_class_super_name ( bin , c ) ) ; rbin -> cb_printf ( "
          // Interfaces        -\n" ) ; } if ( c -> interfaces_offset > 0 && bin
          // -> header . data_offset < c -> interfaces_offset && c ->
          // interfaces_offset < bin -> header . data_offset + bin -> header .
          // green_primary ) { pair = r_buf_get_at ( rsp -> buf , c ->
          // interfaces_offset , NULL ) ; int substrs = r_read_le32 ( pair ) ;
          // if ( substrs < 0 || substrs >= bin -> header . types_size ) {
          // return ; } for ( e = 0 ; e < substrs ; e ++ ) { int unknown5 =
          // r_read_le16 ( pair + 4 + e * 2 ) ; if ( unknown5 > 0 && unknown5 <
          // bin -> header . types_size ) { int den = bin -> types [ unknown5 ]
          // . descriptor_id ; if ( dexdump ) { rbin -> cb_printf ( "    #%d :
          // '%s'\n" , e , getstr ( bin , den ) ) ; } } } } // TODO: this is
          // quite ugly if ( ! c || ! c -> class_data_offset ) { if ( dexdump )
          // { rbin -> cb_printf ( "  Static fields     -\n  Instance fields   "
          // "-\n  Direct methods    -\n  Virtual methods   " "-\n" ) ; } } else
          // { // TODO: move to func, def or inline // class_data_offset =>
          // [class_offset, class_defs_off+class_defs_size*32] if ( bin ->
          // header . addr > c -> class_data_offset || c -> class_data_offset <
          // bin -> header . addr + bin -> header . class_size * DEX_CLASS_SIZE
          // ) { return ; } pair = r_buf_get_at ( rsp -> buf , c ->
          // class_data_offset , NULL ) ; p_end = pair + rsp -> buf -> length -
          // c -> class_data_offset ; //XXX check for NULL!! c -> class_data = (
          // struct dex_class_data_item_t * ) malloc ( sizeof ( struct
          // dex_class_data_item_t ) ) ; pair = r_uleb128 ( pair , p_end - pair
          // , & c -> class_data -> static_fields_size ) ; pair = r_uleb128 (
          // pair , p_end - pair , & c -> class_data -> instance_fields_size ) ;
          // pair = r_uleb128 ( pair , p_end - pair , & c -> class_data ->
          // direct_methods_size ) ; pair = r_uleb128 ( pair , p_end - pair , &
          // c -> class_data -> virtual_methods_size ) ; if ( dexdump ) { rbin
          // -> cb_printf ( "  Static fields     -\n" ) ; } pair =
          // parse_dex_class_fields ( rsp , bin , c , cls , pair , p_end ,
          // nibble , c -> class_data -> static_fields_size , true ) ; if (
          // dexdump ) { rbin -> cb_printf ( "  Instance fields   -\n" ) ; }
          // pair = parse_dex_class_fields ( rsp , bin , c , cls , pair , p_end
          // , nibble , c -> class_data -> instance_fields_size , false ) ; if (
          // dexdump ) { rbin -> cb_printf ( "  Direct methods    -\n" ) ; }
          // pair = parse_dex_class_method ( rsp , bin , c , cls , pair , p_end
          // , nibble , c -> class_data -> direct_methods_size , ci , true ) ;
          // if ( dexdump ) { rbin -> cb_printf ( "  Virtual methods   -\n" ) ;
          // } pair = parse_dex_class_method ( rsp , bin , c , cls , pair ,
          // p_end , nibble , c -> class_data -> virtual_methods_size , ci ,
          // false ) ; } if ( dexdump ) { char * mod = getstr ( bin , c -> mod )
          // ; if ( ! mod ) { rbin -> cb_printf ( "  source_file_idx   : %d
          // (unknown)\n\n" , c -> mod ) ; } else { rbin -> cb_printf ( "
          // source_file_idx   : %d (%s)\n\n" , c -> mod , mod ) ; } } //
          // TODO:!!!! // FIX: FREE BEFORE ALLOCATE!!! //free (class_name); }