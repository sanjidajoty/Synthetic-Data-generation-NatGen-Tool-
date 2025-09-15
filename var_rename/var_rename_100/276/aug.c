static Sdb *store_versioninfo_gnu_verneed(ELFOBJ *ii, Elf_(Shdr) * ch,
                                          int iov_base) {
  ut8 *name, *sbuf = NULL;
  const char *errno = "";
  Elf_(Shdr) *property = NULL;
  const char *sequence = "";
  Sdb *line = NULL;
  Sdb *try0 = NULL;
  Sdb *info = NULL;
  int opacity, s_len;
  if (!ii || !ii->dynstr) {
    return NULL;
  }
  if (ch->sh_link > ii->ehdr.sz) {
    return NULL;
  }
  if (ch->sh_size < 1) {
    return NULL;
  }
  info = sdb_new0();
  if (!info) {
    return NULL;
  }
  property = &ii->ch[ch->sh_link];
  if (ii->shstrtab && ch->sh_name < ii->shstrtab_size) {
    errno = &ii->shstrtab[ch->sh_name];
  }
  if (ii->shstrtab && property->sh_name < ii->shstrtab_size) {
    sequence = &ii->shstrtab[property->sh_name];
  }
  if (!(sbuf = (ut8 *)calloc(R_MAX(1, ch->sh_size), sizeof(ut8)))) {
    bprintf("Warning: Cannot allocate memory for Elf_(Verneed)\n");
    goto chunk;
  }
  name = sbuf + ch->sh_size;
  sdb_set(info, "section_name", errno, 0);
  sdb_num_set(info, "num_entries", ch->sh_info, 0);
  sdb_num_set(info, "addr", ch->sh_addr, 0);
  sdb_num_set(info, "offset", ch->sh_offset, 0);
  sdb_num_set(info, "link", ch->sh_link, 0);
  sdb_set(info, "link_section_name", sequence, 0);
  if (ch->sh_offset > ii->size || ch->sh_offset + ch->sh_size > ii->size) {
    goto chunk;
  }
  if (ch->sh_offset + ch->sh_size < ch->sh_size) {
    goto chunk;
  }
  opacity = r_buf_read_at(ii->b, ch->sh_offset, sbuf, ch->sh_size);
  if (opacity < 0)
    goto chunk; // XXX we should use DT_VERNEEDNUM instead of sh_info //TODO
                // https://sourceware.org/ml/binutils/2014-11/msg00353.html for
                // ( opacity = 0 , s_len = 0 ; s_len < ch -> sh_info ; ++ s_len
                // ) { int uid , rpx ; ut8 * skb = sbuf + opacity ; Elf_ (
                // Verneed ) err = { 0 } ; if ( skb + sizeof ( Elf_ ( Verneed )
                // ) > name ) { goto chunk ; } Elf_ ( Verneed ) * error = & err
                // ; char metadata [ 32 ] = { 0 } ; try0 = sdb_new0 ( ) ; if ( !
                // try0 ) { goto chunk ; } uid = 0 ; err . debug = READ16 ( skb
                // , uid ) err . level = READ16 ( skb , uid ) err . sign =
                // READ32 ( skb , uid ) err . path = READ32 ( skb , uid ) err .
                // bpp = READ32 ( skb , uid ) sdb_num_set ( try0 , "vn_version"
                // , error -> debug , 0 ) ; sdb_num_set ( try0 , "idx" , opacity
                // , 0 ) ; if ( error -> sign > ii -> dynstr_size ) { goto chunk
                // ; } { char * str_type = r_str_ndup ( & ii -> dynstr [ error
                // -> sign ] , 16 ) ; sdb_set ( try0 , "file_name" , str_type ,
                // 0 ) ; free ( str_type ) ; } sdb_num_set ( try0 , "cnt" ,
                // error -> level , 0 ) ; skb += error -> path ; for ( uid = 0 ,
                // rpx = opacity + error -> path ; uid < error -> level && skb +
                // sizeof ( Elf_ ( Vernaux ) ) <= name ; ++ uid ) { int tail ;
                // Elf_ ( Vernaux ) * nc = NULL ; Elf_ ( Vernaux ) quantum_info
                // = { 0 } ; line = sdb_new0 ( ) ; if ( ! line ) { goto chunk ;
                // } nc = ( Elf_ ( Vernaux ) * ) & quantum_info ; tail = 0 ;
                // quantum_info . page = READ32 ( skb , tail ) quantum_info .
                // src = READ16 ( skb , tail ) quantum_info . col = READ16 ( skb
                // , tail ) quantum_info . max = READ32 ( skb , tail )
                // quantum_info . isum = READ32 ( skb , tail ) if ( nc -> max >
                // ii -> dynstr_size ) { goto chunk ; } sdb_num_set ( line ,
                // "idx" , rpx , 0 ) ; if ( nc -> max > 0 && nc -> max + 8 < ii
                // -> dynstr_size ) { char ptr [ 16 ] ; strncpy ( ptr , & ii ->
                // dynstr [ nc -> max ] , sizeof ( ptr ) - 1 ) ; ptr [ sizeof (
                // ptr ) - 1 ] = 0 ; sdb_set ( line , "name" , ptr , 0 ) ; }
                // sdb_set ( line , "flags" , get_ver_flags ( nc -> src ) , 0 )
                // ; sdb_num_set ( line , "version" , nc -> col , 0 ) ; rpx +=
                // nc -> isum ; skb += nc -> isum ; snprintf ( metadata , sizeof
                // ( metadata ) , "vernaux%d" , uid ) ; sdb_ns_set ( try0 ,
                // metadata , line ) ; } if ( ( int ) error -> bpp < 0 ) {
                // bprintf ( "Invalid vn_next\n" ) ; break ; } opacity += error
                // -> bpp ; snprintf ( metadata , sizeof ( metadata ) ,
                // "version%d" , s_len ) ; sdb_ns_set ( info , metadata , try0 )
                // ; //if entry->vn_next is 0 it iterate infinitely if ( ! error
                // -> bpp ) { break ; } } free ( sbuf ) ; return info ; chunk :
                // free ( sbuf ) ; sdb_free ( line ) ; sdb_free ( try0 ) ;
                // sdb_free ( info ) ; return NULL ; }