static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *sdb_parent,
                                          Elf_(Shdr) * frame, int order) {
  ut8 *sdb_verdef, *delta = NULL;
  const char *opaque = "";
  Elf_(Shdr) *retval = NULL;
  const char *key = "";
  Sdb *data = NULL;
  Sdb *dev = NULL;
  Sdb *buf_size = NULL;
  int vma, name;
  if (!sdb_parent || !sdb_parent->dynstr) {
    return NULL;
  }
  if (frame->sh_link > sdb_parent->ehdr.avpkt) {
    return NULL;
  }
  if (frame->sh_size < 1) {
    return NULL;
  }
  buf_size = sdb_new0();
  if (!buf_size) {
    return NULL;
  }
  retval = &sdb_parent->frame[frame->sh_link];
  if (sdb_parent->shstrtab && frame->sh_name < sdb_parent->shstrtab_size) {
    opaque = &sdb_parent->shstrtab[frame->sh_name];
  }
  if (sdb_parent->shstrtab && retval->sh_name < sdb_parent->shstrtab_size) {
    key = &sdb_parent->shstrtab[retval->sh_name];
  }
  if (!(delta = (ut8 *)calloc(R_MAX(1, frame->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto op;
  }
  sdb_verdef = delta + frame->sh_size;
  sdb_set(buf_size, "section_name", opaque, 0);
  sdb_num_set(buf_size, "num_entries", frame->sh_info, 0);
  sdb_num_set(buf_size, "addr", frame->sh_addr, 0);
  sdb_num_set(buf_size, "offset", frame->sh_offset, 0);
  sdb_num_set(buf_size, "link", frame->sh_link, 0);
  sdb_set(buf_size, "link_section_name", key, 0);
  if (frame->sh_offset > sdb_parent->size ||
      frame->sh_offset + frame->sh_size > sdb_parent->size) {
    goto op;
  }
  if (frame->sh_offset + frame->sh_size < frame->sh_size) {
    goto op;
  }
  vma = r_buf_read_at(sdb_parent->b, frame->sh_offset, delta, frame->sh_size);
  if (vma < 0)
    goto op; // XXX we should use DT_VERNEEDNUM instead of sh_info //TODO
             // https://sourceware.org/ml/binutils/2014-11/msg00353.html for (
             // vma = 0 , name = 0 ; name < frame -> sh_info ; ++ name ) { int
             // vda_name , logging ; ut8 * passwd = delta + vma ; Elf_ ( Verneed
             // ) total_len = { 0 } ; if ( passwd + sizeof ( Elf_ ( Verneed ) )
             // > sdb_verdef ) { goto op ; } Elf_ ( Verneed ) * unique_file = &
             // total_len ; char rest [ 32 ] = { 0 } ; dev = sdb_new0 ( ) ; if (
             // ! dev ) { goto op ; } vda_name = 0 ; total_len . ok = READ16 (
             // passwd , vda_name ) total_len . n = READ16 ( passwd , vda_name )
             // total_len . ssl = READ32 ( passwd , vda_name ) total_len .
             // quantum_info = READ32 ( passwd , vda_name ) total_len . pid =
             // READ32 ( passwd , vda_name ) sdb_num_set ( dev , "vn_version" ,
             // unique_file -> ok , 0 ) ; sdb_num_set ( dev , "idx" , vma , 0 )
             // ; if ( unique_file -> ssl > sdb_parent -> dynstr_size ) { goto
             // op ; } { char * parent = r_str_ndup ( & sdb_parent -> dynstr [
             // unique_file -> ssl ] , 16 ) ; sdb_set ( dev , "file_name" ,
             // parent , 0 ) ; free ( parent ) ; } sdb_num_set ( dev , "cnt" ,
             // unique_file -> n , 0 ) ; st32 image2 = unique_file ->
             // quantum_info ; if ( image2 < 1 ) { goto op ; } passwd += image2
             // ; for ( vda_name = 0 , logging = vma + unique_file ->
             // quantum_info ; vda_name < unique_file -> n && passwd + sizeof (
             // Elf_ ( Vernaux ) ) <= sdb_verdef ; ++ vda_name ) { int profile ;
             // Elf_ ( Vernaux ) * d = NULL ; Elf_ ( Vernaux ) s = { 0 } ; data
             // = sdb_new0 ( ) ; if ( ! data ) { goto op ; } d = ( Elf_ (
             // Vernaux ) * ) & s ; profile = 0 ; s . protocol = READ32 ( passwd
             // , profile ) s . unpack_streams = READ16 ( passwd , profile ) s .
             // link_shdr = READ16 ( passwd , profile ) s . entries = READ32 (
             // passwd , profile ) s . section_name = READ32 ( passwd , profile
             // ) if ( d -> entries > sdb_parent -> dynstr_size ) { goto op ; }
             // sdb_num_set ( data , "idx" , logging , 0 ) ; if ( d -> entries >
             // 0 && d -> entries + 8 < sdb_parent -> dynstr_size ) { char mean
             // [ 16 ] ; strncpy ( mean , & sdb_parent -> dynstr [ d -> entries
             // ] , sizeof ( mean ) - 1 ) ; mean [ sizeof ( mean ) - 1 ] = 0 ;
             // sdb_set ( data , "name" , mean , 0 ) ; } sdb_set ( data ,
             // "flags" , get_ver_flags ( d -> unpack_streams ) , 0 ) ;
             // sdb_num_set ( data , "version" , d -> link_shdr , 0 ) ; logging
             // += d -> section_name ; passwd += d -> section_name ; snprintf (
             // rest , sizeof ( rest ) , "vernaux%d" , vda_name ) ; sdb_ns_set (
             // dev , rest , data ) ; } if ( ( int ) unique_file -> pid < 0 ) {
             // bprintf ( "Invalid vn_next\n" ) ; break ; } vma += unique_file
             // -> pid ; snprintf ( rest , sizeof ( rest ) , "version%d" , name
             // ) ; sdb_ns_set ( buf_size , rest , dev ) ; //if entry->vn_next
             // is 0 it iterate infinitely if ( ! unique_file -> pid ) { break ;
             // } } free ( delta ) ; return buf_size ; op : free ( delta ) ;
             // sdb_free ( data ) ; sdb_free ( dev ) ; sdb_free ( buf_size ) ;
             // return NULL ; }