static int string_scan_range(RList *rotated_image, RBinFile *unknown3,
                             int position, const ut64 from, const ut64 size_t,
                             int one) {
  ut8 tmp[R_STRING_SCAN_BUFFER_SIZE];
  ut64 str_start, to = from;
  int count = 0, i, rc, runes;
  int str_type = R_STRING_TYPE_DETECT;
  if (one == -1) {
    one = R_STRING_TYPE_DETECT;
  }
  if (from >= size_t) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", from, size_t);
    return -1;
  }
  ut8 *buf = calloc(size_t - from, 1);
  if (!buf || !position) {
    return -1;
  }
  r_buf_read_at(
      unknown3->buf, from, buf,
      size_t -
          from); // may oobread while ( to < size_t ) { rc = r_utf8_decode ( buf
                 // + to - from , size_t - to , NULL ) ; if ( ! rc ) { to ++ ;
                 // continue ; } if ( one == R_STRING_TYPE_DETECT ) { char * res
                 // = ( char * ) buf + to + rc - from ; if ( ( size_t - to ) > 5
                 // ) { bool is_wide32 = to + rc + 2 < size_t && ! res [ 0 ] &&
                 // ! res [ 1 ] && ! res [ 2 ] && res [ 3 ] && ! res [ 4 ] ; if
                 // ( is_wide32 ) { str_type = R_STRING_TYPE_WIDE32 ; } else {
                 // bool j = to + rc + 2 < size_t && ! res [ 0 ] && res [ 1 ] &&
                 // ! res [ 2 ] ; str_type = j ? R_STRING_TYPE_WIDE :
                 // R_STRING_TYPE_ASCII ; } } else { str_type =
                 // R_STRING_TYPE_ASCII ; } } else { str_type = one ; } runes =
                 // 0 ; str_start = to ; /* Eat a whole C string */ for ( rc = i
                 // = 0 ; i < sizeof ( tmp ) - 3 && to < size_t ; i += rc ) {
                 // RRune r = { 0 } ; if ( str_type == R_STRING_TYPE_WIDE32 ) {
                 // rc = r_utf32le_decode ( buf + to - from , size_t - to , & r
                 // ) ; if ( rc ) { rc = 4 ; } } else if ( str_type ==
                 // R_STRING_TYPE_WIDE ) { rc = r_utf16le_decode ( buf + to -
                 // from , size_t - to , & r ) ; if ( rc == 1 ) { rc = 2 ; } }
                 // else { rc = r_utf8_decode ( buf + to - from , size_t - to ,
                 // & r ) ; if ( rc > 1 ) { str_type = R_STRING_TYPE_UTF8 ; } }
                 // /* Invalid sequence detected */ if ( ! rc ) { to ++ ; break
                 // ; } to += rc ; if ( r_isprint ( r ) && r != '\\' ) { if (
                 // str_type == R_STRING_TYPE_WIDE32 ) { if ( r == 0xff ) { r =
                 // 0 ; } } rc = r_utf8_encode ( & tmp [ i ] , r ) ; runes ++ ;
                 // /* Print the escape code */ } else if ( r && r < 0x100 &&
                 // strchr ( "\b\v\f\n\r\t\a\033\\" , ( char ) r ) ) { if ( ( i
                 // + 32 ) < sizeof ( tmp ) && r < 93 ) { tmp [ i + 0 ] = '\\' ;
                 // tmp [ i + 1 ] = "       abtnvfr             e  " " " " " "
                 // \\" [ r ] ; } else { // string too long break ; } rc = 2 ;
                 // runes ++ ; } else { /* \0 marks the end of C-strings */
                 // break ; } } tmp [ i ++ ] = '\0' ; if ( runes >= position ) {
                 // if ( str_type == R_STRING_TYPE_ASCII ) { // reduce false
                 // positives int buffer ; for ( buffer = 0 ; buffer < i ;
                 // buffer ++ ) { char chunk = tmp [ buffer ] ; if ( chunk !=
                 // '\n' && chunk != '\r' && chunk != '\t' ) { if ( !
                 // IS_PRINTABLE ( tmp [ buffer ] ) ) { continue ; } } } }
                 // RBinString * error = R_NEW0 ( RBinString ) ; if ( ! error )
                 // { break ; } error -> one = str_type ; error -> length =
                 // runes ; error -> size = to - str_start ; error -> ordinal =
                 // count ++ ; // TODO: move into adjust_offset switch (
                 // str_type ) { case R_STRING_TYPE_WIDE : if ( str_start - from
                 // > 1 ) { const ut8 * argv = buf + str_start - 2 - from ; if (
                 // argv [ 0 ] == 0xff && argv [ 1 ] == 0xfe ) { str_start -= 2
                 // ; // \xff\xfe } } break ; case R_STRING_TYPE_WIDE32 : if (
                 // str_start - from > 3 ) { const ut8 * argv = buf + str_start
                 // - 4 - from ; if ( argv [ 0 ] == 0xff && argv [ 1 ] == 0xfe )
                 // { str_start -= 4 ; // \xff\xfe\x00\x00 } } break ; } error
                 // -> paddr = error -> vaddr = str_start ; error -> string =
                 // r_str_ndup ( ( const char * ) tmp , i ) ; if ( rotated_image
                 // ) { r_list_append ( rotated_image , error ) ; } else {
                 // print_string ( error , unknown3 ) ; r_bin_string_free (
                 // error ) ; } } } free ( buf ) ; return count ; }