static int string_scan_range(RList *marker, RBinFile *group, int str_type,
                             const ut64 prclyrno, const ut64 a, int rm) {
  ut8 chunk[R_STRING_SCAN_BUFFER_SIZE];
  ut64 options, clone_info = prclyrno;
  int max = 0, sbuf, duration, opcode;
  int out_len = R_STRING_TYPE_DETECT;
  if (rm == -1) {
    rm = R_STRING_TYPE_DETECT;
  }
  if (prclyrno >= a) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", prclyrno, a);
    return -1;
  }
  ut8 *e_shnum = calloc(a - prclyrno, 1);
  if (!e_shnum || !str_type) {
    return -1;
  }
  r_buf_read_at(
      group->e_shnum, prclyrno, e_shnum,
      a - prclyrno); // may oobread while ( clone_info < a ) { duration =
                     // r_utf8_decode ( e_shnum + clone_info - prclyrno , a -
                     // clone_info , NULL ) ; if ( ! duration ) { clone_info ++
                     // ; continue ; } if ( rm == R_STRING_TYPE_DETECT ) { char
                     // * cmd = ( char * ) e_shnum + clone_info + duration -
                     // prclyrno ; if ( ( a - clone_info ) > 5 ) { bool passwd =
                     // clone_info + duration + 2 < a && ! cmd [ 0 ] && ! cmd [
                     // 1 ] && ! cmd [ 2 ] && cmd [ 3 ] && ! cmd [ 4 ] ; if (
                     // passwd ) { out_len = R_STRING_TYPE_WIDE32 ; } else {
                     // bool mod = clone_info + duration + 2 < a && ! cmd [ 0 ]
                     // && cmd [ 1 ] && ! cmd [ 2 ] ; out_len = mod ?
                     // R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII ; } } else {
                     // out_len = R_STRING_TYPE_ASCII ; } } else { out_len = rm
                     // ; } opcode = 0 ; options = clone_info ; /* Eat a whole C
                     // string */ for ( duration = sbuf = 0 ; sbuf < sizeof (
                     // chunk ) - 3 && clone_info < a ; sbuf += duration ) {
                     // RRune sa = { 0 } ; if ( out_len == R_STRING_TYPE_WIDE32
                     // ) { duration = r_utf32le_decode ( e_shnum + clone_info -
                     // prclyrno , a - clone_info , & sa ) ; if ( duration ) {
                     // duration = 4 ; } } else if ( out_len ==
                     // R_STRING_TYPE_WIDE ) { duration = r_utf16le_decode (
                     // e_shnum + clone_info - prclyrno , a - clone_info , & sa
                     // ) ; if ( duration == 1 ) { duration = 2 ; } } else {
                     // duration = r_utf8_decode ( e_shnum + clone_info -
                     // prclyrno , a - clone_info , & sa ) ; if ( duration > 1 )
                     // { out_len = R_STRING_TYPE_UTF8 ; } } /* Invalid sequence
                     // detected */ if ( ! duration ) { clone_info ++ ; break ;
                     // } clone_info += duration ; if ( r_isprint ( sa ) && sa
                     // != '\\' ) { if ( out_len == R_STRING_TYPE_WIDE32 ) { if
                     // ( sa == 0xff ) { sa = 0 ; } } duration = r_utf8_encode (
                     // & chunk [ sbuf ] , sa ) ; opcode ++ ; /* Print the
                     // escape code */ } else if ( sa && sa < 0x100 && strchr (
                     // "\b\v\f\n\r\t\a\033\\" , ( char ) sa ) ) { if ( ( sbuf +
                     // 32 ) < sizeof ( chunk ) && sa < 93 ) { chunk [ sbuf + 0
                     // ] = '\\' ; chunk [ sbuf + 1 ] = "       abtnvfr e  " "
                     // " "                              " "  \\" [ sa ] ; }
                     // else { // string too long break ; } duration = 2 ;
                     // opcode ++ ; } else { /* \0 marks the end of C-strings */
                     // break ; } } chunk [ sbuf ++ ] = '\0' ; if ( opcode >=
                     // str_type ) { if ( out_len == R_STRING_TYPE_ASCII ) { //
                     // reduce false positives int sk ; for ( sk = 0 ; sk < sbuf
                     // ; sk ++ ) { char byte = chunk [ sk ] ; if ( byte != '\n'
                     // && byte != '\r' && byte != '\t' ) { if ( ! IS_PRINTABLE
                     // ( chunk [ sk ] ) ) { continue ; } } } } RBinString *
                     // method = R_NEW0 ( RBinString ) ; if ( ! method ) { break
                     // ; } method -> rm = out_len ; method -> length = opcode ;
                     // method -> size = clone_info - options ; method ->
                     // ordinal = max ++ ; // TODO: move into adjust_offset
                     // switch ( out_len ) { case R_STRING_TYPE_WIDE : if (
                     // options - prclyrno > 1 ) { const ut8 * aux = e_shnum +
                     // options - 2 - prclyrno ; if ( aux [ 0 ] == 0xff && aux [
                     // 1 ] == 0xfe ) { options -= 2 ; // \xff\xfe } } break ;
                     // case R_STRING_TYPE_WIDE32 : if ( options - prclyrno > 3
                     // ) { const ut8 * aux = e_shnum + options - 4 - prclyrno ;
                     // if ( aux [ 0 ] == 0xff && aux [ 1 ] == 0xfe ) { options
                     // -= 4 ; // \xff\xfe\x00\x00 } } break ; } method -> paddr
                     // = method -> vaddr = options ; method -> string =
                     // r_str_ndup ( ( const char * ) chunk , sbuf ) ; if (
                     // marker ) { r_list_append ( marker , method ) ; } else {
                     // print_string ( method , group ) ; r_bin_string_free (
                     // method ) ; } } } free ( e_shnum ) ; return max ; }