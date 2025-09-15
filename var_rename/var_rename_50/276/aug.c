static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *settings,
                                          Elf_(Shdr) * tile_width, int sz) {
  ut8 *end, *rm = NULL;
  const char *section_name = "";
  Elf_(Shdr) *clone_info = NULL;
  const char *prcvind = "";
  Sdb *str_start = NULL;
  Sdb *pin = NULL;
  Sdb *name_len = NULL;
  int i, cnt;
  if (!settings || !settings->dynstr) {
    return NULL;
  }
  if (tile_width->sh_link > settings->ehdr.psd_info) {
    return NULL;
  }
  if (tile_width->sh_size < 1) {
    return NULL;
  }
  name_len = sdb_new0();
  if (!name_len) {
    return NULL;
  }
  clone_info = &settings->tile_width[tile_width->sh_link];
  if (settings->shstrtab && tile_width->sh_name < settings->shstrtab_size) {
    section_name = &settings->shstrtab[tile_width->sh_name];
  }
  if (settings->shstrtab && clone_info->sh_name < settings->shstrtab_size) {
    prcvind = &settings->shstrtab[clone_info->sh_name];
  }
  if (!(rm = (ut8 *)calloc(R_MAX(1, tile_width->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto beach;
  }
  end = rm + tile_width->sh_size;
  sdb_set(name_len, "section_name", section_name, 0);
  sdb_num_set(name_len, "num_entries", tile_width->sh_info, 0);
  sdb_num_set(name_len, "addr", tile_width->sh_addr, 0);
  sdb_num_set(name_len, "offset", tile_width->sh_offset, 0);
  sdb_num_set(name_len, "link", tile_width->sh_link, 0);
  sdb_set(name_len, "link_section_name", prcvind, 0);
  if (tile_width->sh_offset > settings->size ||
      tile_width->sh_offset + tile_width->sh_size > settings->size) {
    goto beach;
  }
  if (tile_width->sh_offset + tile_width->sh_size < tile_width->sh_size) {
    goto beach;
  }
  i = r_buf_read_at(settings->b, tile_width->sh_offset, rm,
                    tile_width->sh_size);
  if (i < 0)
    goto beach; // XXX we should use DT_VERNEEDNUM instead of sh_info //TODO
                // https://sourceware.org/ml/binutils/2014-11/msg00353.html for
                // ( i = 0 , cnt = 0 ; cnt < tile_width -> sh_info ; ++ cnt ) {
                // int mem , number ; ut8 * vstart = rm + i ; Elf_ ( Verneed )
                // vvn = { 0 } ; if ( vstart + sizeof ( Elf_ ( Verneed ) ) > end
                // ) { goto beach ; } Elf_ ( Verneed ) * entry = & vvn ; char ii
                // [ 32 ] = { 0 } ; pin = sdb_new0 ( ) ; if ( ! pin ) { goto
                // beach ; } mem = 0 ; vvn . vn_version = READ16 ( vstart , mem
                // ) vvn . uint64_t = READ16 ( vstart , mem ) vvn . vn_file =
                // READ32 ( vstart , mem ) vvn . iov_len = READ32 ( vstart , mem
                // ) vvn . vn_next = READ32 ( vstart , mem ) sdb_num_set ( pin ,
                // "vn_version" , entry -> vn_version , 0 ) ; sdb_num_set ( pin
                // , "idx" , i , 0 ) ; if ( entry -> vn_file > settings ->
                // dynstr_size ) { goto beach ; } { char * s = r_str_ndup ( &
                // settings -> dynstr [ entry -> vn_file ] , 16 ) ; sdb_set (
                // pin , "file_name" , s , 0 ) ; free ( s ) ; } sdb_num_set (
                // pin , "cnt" , entry -> uint64_t , 0 ) ; vstart += entry ->
                // iov_len ; for ( mem = 0 , number = i + entry -> iov_len ; mem
                // < entry -> uint64_t && vstart + sizeof ( Elf_ ( Vernaux ) )
                // <= end ; ++ mem ) { int k ; Elf_ ( Vernaux ) * aux = NULL ;
                // Elf_ ( Vernaux ) vaux = { 0 } ; str_start = sdb_new0 ( ) ; if
                // ( ! str_start ) { goto beach ; } aux = ( Elf_ ( Vernaux ) * )
                // & vaux ; k = 0 ; vaux . vna_hash = READ32 ( vstart , k ) vaux
                // . rq_nvec = READ16 ( vstart , k ) vaux . tv_sec = READ16 (
                // vstart , k ) vaux . key = READ32 ( vstart , k ) vaux . a =
                // READ32 ( vstart , k ) if ( aux -> key > settings ->
                // dynstr_size ) { goto beach ; } sdb_num_set ( str_start ,
                // "idx" , number , 0 ) ; if ( aux -> key > 0 && aux -> key + 8
                // < settings -> dynstr_size ) { char name [ 16 ] ; strncpy (
                // name , & settings -> dynstr [ aux -> key ] , sizeof ( name )
                // - 1 ) ; name [ sizeof ( name ) - 1 ] = 0 ; sdb_set (
                // str_start , "name" , name , 0 ) ; } sdb_set ( str_start ,
                // "flags" , get_ver_flags ( aux -> rq_nvec ) , 0 ) ;
                // sdb_num_set ( str_start , "version" , aux -> tv_sec , 0 ) ;
                // number += aux -> a ; vstart += aux -> a ; snprintf ( ii ,
                // sizeof ( ii ) , "vernaux%d" , mem ) ; sdb_ns_set ( pin , ii ,
                // str_start ) ; } if ( ( int ) entry -> vn_next < 0 ) { bprintf
                // ( "Invalid vn_next\n" ) ; break ; } i += entry -> vn_next ;
                // snprintf ( ii , sizeof ( ii ) , "version%d" , cnt ) ;
                // sdb_ns_set ( name_len , ii , pin ) ; //if entry->vn_next is 0
                // it iterate infinitely if ( ! entry -> vn_next ) { break ; } }
                // free ( rm ) ; return name_len ; beach : free ( rm ) ;
                // sdb_free ( str_start ) ; sdb_free ( pin ) ; sdb_free (
                // name_len ) ; return NULL ; }