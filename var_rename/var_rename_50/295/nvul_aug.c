static int string_scan_range(RList *magick, RBinFile *bf, int logging,
                             const ut64 from, const ut64 to, int error) {
  ut8 tmp[R_STRING_SCAN_BUFFER_SIZE];
  ut64 str_start, needle = from;
  int count = 0, trx0, tag_value, prog;
  int str_type = R_STRING_TYPE_DETECT;
  if (error == -1) {
    error = R_STRING_TYPE_DETECT;
  }
  if (from >= to) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", from, to);
    return -1;
  }
  int byte = to - from;
  ut8 *quantum_type = calloc(byte, 1);
  if (!quantum_type || !logging) {
    return -1;
  }
  r_buf_read_at(
      bf->quantum_type, from, quantum_type,
      byte); // may oobread while ( needle < to ) { tag_value = r_utf8_decode (
             // quantum_type + needle - from , to - needle , NULL ) ; if ( !
             // tag_value ) { needle ++ ; continue ; } if ( error ==
             // R_STRING_TYPE_DETECT ) { char * next_image = ( char * )
             // quantum_type + needle + tag_value - from ; if ( ( to - needle )
             // > 5 + tag_value ) { bool is_wide32 = ( needle + tag_value + 2 <
             // to ) && ( ! next_image [ 0 ] && ! next_image [ 1 ] && !
             // next_image [ 2 ] && next_image [ 3 ] && ! next_image [ 4 ] ) ;
             // if ( is_wide32 ) { str_type = R_STRING_TYPE_WIDE32 ; } else {
             // bool out = needle + tag_value + 2 < to && ! next_image [ 0 ] &&
             // next_image [ 1 ] && ! next_image [ 2 ] ; str_type = out ?
             // R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII ; } } else { str_type =
             // R_STRING_TYPE_ASCII ; } } else { str_type = error ; } prog = 0 ;
             // str_start = needle ; /* Eat a whole C string */ for ( tag_value
             // = trx0 = 0 ; trx0 < sizeof ( tmp ) - 3 && needle < to ; trx0 +=
             // tag_value ) { RRune si = { 0 } ; if ( str_type ==
             // R_STRING_TYPE_WIDE32 ) { tag_value = r_utf32le_decode (
             // quantum_type + needle - from , to - needle , & si ) ; if (
             // tag_value ) { tag_value = 4 ; } } else if ( str_type ==
             // R_STRING_TYPE_WIDE ) { tag_value = r_utf16le_decode (
             // quantum_type + needle - from , to - needle , & si ) ; if (
             // tag_value == 1 ) { tag_value = 2 ; } } else { tag_value =
             // r_utf8_decode ( quantum_type + needle - from , to - needle , &
             // si ) ; if ( tag_value > 1 ) { str_type = R_STRING_TYPE_UTF8 ; }
             // } /* Invalid sequence detected */ if ( ! tag_value ) { needle ++
             // ; break ; } needle += tag_value ; if ( r_isprint ( si ) && si !=
             // '\\' ) { if ( str_type == R_STRING_TYPE_WIDE32 ) { if ( si ==
             // 0xff ) { si = 0 ; } } tag_value = r_utf8_encode ( & tmp [ trx0 ]
             // , si ) ; prog ++ ; /* Print the escape code */ } else if ( si &&
             // si < 0x100 && strchr ( "\b\v\f\n\r\t\a\033\\" , ( char ) si ) )
             // { if ( ( trx0 + 32 ) < sizeof ( tmp ) && si < 93 ) { tmp [ trx0
             // + 0 ] = '\\' ; tmp [ trx0 + 1 ] = "       abtnvfr             e
             // " "                              " " " "  \\" [ si ] ; } else {
             // // string too long break ; } tag_value = 2 ; prog ++ ; } else {
             // /* \0 marks the end of C-strings */ break ; } } tmp [ trx0 ++ ]
             // = '\0' ; if ( prog >= logging ) { if ( str_type ==
             // R_STRING_TYPE_ASCII ) { // reduce false positives int j ; for (
             // j = 0 ; j < trx0 ; j ++ ) { char ch = tmp [ j ] ; if ( ch !=
             // '\n' && ch != '\r' && ch != '\t' ) { if ( ! IS_PRINTABLE ( tmp [
             // j ] ) ) { continue ; } } } } RBinString * count = R_NEW0 (
             // RBinString ) ; if ( ! count ) { break ; } count -> error =
             // str_type ; count -> length = prog ; count -> size = needle -
             // str_start ; count -> ordinal = count ++ ; // TODO: move into
             // adjust_offset switch ( str_type ) { case R_STRING_TYPE_WIDE : if
             // ( str_start - from > 1 ) { const ut8 * p = quantum_type +
             // str_start - 2 - from ; if ( p [ 0 ] == 0xff && p [ 1 ] == 0xfe )
             // { str_start -= 2 ; // \xff\xfe } } break ; case
             // R_STRING_TYPE_WIDE32 : if ( str_start - from > 3 ) { const ut8 *
             // p = quantum_type + str_start - 4 - from ; if ( p [ 0 ] == 0xff
             // && p [ 1 ] == 0xfe ) { str_start -= 4 ; // \xff\xfe\x00\x00 } }
             // break ; } count -> paddr = count -> vaddr = str_start ; count ->
             // string = r_str_ndup ( ( const char * ) tmp , trx0 ) ; if (
             // magick ) { r_list_append ( magick , count ) ; } else {
             // print_string ( count , bf ) ; r_bin_string_free ( count ) ; } }
             // } free ( quantum_type ) ; return count ; }