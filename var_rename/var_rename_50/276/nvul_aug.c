static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *bin, Elf_(Shdr) * shdr,
                                          int sz) {
  ut8 *end, *oldval = NULL;
  const char *section_name = "";
  Elf_(Shdr) *link_shdr = NULL;
  const char *debug = "";
  Sdb *filename = NULL;
  Sdb *source = NULL;
  Sdb *sdb = NULL;
  int i, cnt;
  if (!bin || !bin->dynstr) {
    return NULL;
  }
  if (shdr->sh_link > bin->ehdr.first) {
    return NULL;
  }
  if (shdr->sh_size < 1) {
    return NULL;
  }
  sdb = sdb_new0();
  if (!sdb) {
    return NULL;
  }
  link_shdr = &bin->shdr[shdr->sh_link];
  if (bin->shstrtab && shdr->sh_name < bin->shstrtab_size) {
    section_name = &bin->shstrtab[shdr->sh_name];
  }
  if (bin->shstrtab && link_shdr->sh_name < bin->shstrtab_size) {
    debug = &bin->shstrtab[link_shdr->sh_name];
  }
  if (!(oldval = (ut8 *)calloc(R_MAX(1, shdr->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto image_info;
  }
  end = oldval + shdr->sh_size;
  sdb_set(sdb, "section_name", section_name, 0);
  sdb_num_set(sdb, "num_entries", shdr->sh_info, 0);
  sdb_num_set(sdb, "addr", shdr->sh_addr, 0);
  sdb_num_set(sdb, "offset", shdr->sh_offset, 0);
  sdb_num_set(sdb, "link", shdr->sh_link, 0);
  sdb_set(sdb, "link_section_name", debug, 0);
  if (shdr->sh_offset > bin->size ||
      shdr->sh_offset + shdr->sh_size > bin->size) {
    goto image_info;
  }
  if (shdr->sh_offset + shdr->sh_size < shdr->sh_size) {
    goto image_info;
  }
  i = r_buf_read_at(bin->b, shdr->sh_offset, oldval, shdr->sh_size);
  if (i < 0)
    goto image_info; // XXX we should use DT_VERNEEDNUM instead of sh_info
                     // //TODO
                     // https://sourceware.org/ml/binutils/2014-11/msg00353.html
                     // for ( i = 0 , cnt = 0 ; cnt < shdr -> sh_info ; ++ cnt )
                     // { int prev , exception ; ut8 * vstart = oldval + i ;
                     // Elf_ ( Verneed ) vvn = { 0 } ; if ( vstart + sizeof (
                     // Elf_ ( Verneed ) ) > end ) { goto image_info ; } Elf_ (
                     // Verneed ) * entry = & vvn ; char key [ 32 ] = { 0 } ;
                     // source = sdb_new0 ( ) ; if ( ! source ) { goto
                     // image_info ; } prev = 0 ; vvn . buf_size = READ16 (
                     // vstart , prev ) vvn . vn_cnt = READ16 ( vstart , prev )
                     // vvn . vn_file = READ32 ( vstart , prev ) vvn .
                     // parameters = READ32 ( vstart , prev ) vvn . reg = READ32
                     // ( vstart , prev ) sdb_num_set ( source , "vn_version" ,
                     // entry -> buf_size , 0 ) ; sdb_num_set ( source , "idx" ,
                     // i , 0 ) ; if ( entry -> vn_file > bin -> dynstr_size ) {
                     // goto image_info ; } { char * field = r_str_ndup ( & bin
                     // -> dynstr [ entry -> vn_file ] , 16 ) ; sdb_set ( source
                     // , "file_name" , field , 0 ) ; free ( field ) ; }
                     // sdb_num_set ( source , "cnt" , entry -> vn_cnt , 0 ) ;
                     // st32 vnaux = entry -> parameters ; if ( vnaux < 1 ) {
                     // goto image_info ; } vstart += vnaux ; for ( prev = 0 ,
                     // exception = i + entry -> parameters ; prev < entry ->
                     // vn_cnt && vstart + sizeof ( Elf_ ( Vernaux ) ) <= end ;
                     // ++ prev ) { int tv_sec ; Elf_ ( Vernaux ) * next = NULL
                     // ; Elf_ ( Vernaux ) obj = { 0 } ; filename = sdb_new0 ( )
                     // ; if ( ! filename ) { goto image_info ; } next = ( Elf_
                     // ( Vernaux ) * ) & obj ; tv_sec = 0 ; obj . module =
                     // READ32 ( vstart , tv_sec ) obj . argc = READ16 ( vstart
                     // , tv_sec ) obj . __user = READ16 ( vstart , tv_sec ) obj
                     // . sin_port = READ32 ( vstart , tv_sec ) obj . vna_next =
                     // READ32 ( vstart , tv_sec ) if ( next -> sin_port > bin
                     // -> dynstr_size ) { goto image_info ; } sdb_num_set (
                     // filename , "idx" , exception , 0 ) ; if ( next ->
                     // sin_port > 0 && next -> sin_port + 8 < bin ->
                     // dynstr_size ) { char name [ 16 ] ; strncpy ( name , &
                     // bin -> dynstr [ next -> sin_port ] , sizeof ( name ) - 1
                     // ) ; name [ sizeof ( name ) - 1 ] = 0 ; sdb_set (
                     // filename , "name" , name , 0 ) ; } sdb_set ( filename ,
                     // "flags" , get_ver_flags ( next -> argc ) , 0 ) ;
                     // sdb_num_set ( filename , "version" , next -> __user , 0
                     // ) ; exception += next -> vna_next ; vstart += next ->
                     // vna_next ; snprintf ( key , sizeof ( key ) , "vernaux%d"
                     // , prev ) ; sdb_ns_set ( source , key , filename ) ; } if
                     // ( ( int ) entry -> reg < 0 ) { bprintf ( "Invalid
                     // vn_next\n" ) ; break ; } i += entry -> reg ; snprintf (
                     // key , sizeof ( key ) , "version%d" , cnt ) ; sdb_ns_set
                     // ( sdb , key , source ) ; //if entry->vn_next is 0 it
                     // iterate infinitely if ( ! entry -> reg ) { break ; } }
                     // free ( oldval ) ; return sdb ; image_info : free (
                     // oldval ) ; sdb_free ( filename ) ; sdb_free ( source ) ;
                     // sdb_free ( sdb ) ; return NULL ; }