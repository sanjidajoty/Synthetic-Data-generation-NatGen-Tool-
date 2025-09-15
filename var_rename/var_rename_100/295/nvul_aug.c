static int string_scan_range(RList *p, RBinFile *bit, int width,
                             const ut64 image, const ut64 second,
                             int min_offset) {
  ut8 col[R_STRING_SCAN_BUFFER_SIZE];
  ut64 old_bit_depth, types_size = image;
  int tmp2 = 0, compression, stream, error;
  int file_size = R_STRING_TYPE_DETECT;
  if (min_offset == -1) {
    min_offset = R_STRING_TYPE_DETECT;
  }
  if (image >= second) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", image, second);
    return -1;
  }
  int ts = second - image;
  ut8 *magick = calloc(ts, 1);
  if (!magick || !width) {
    return -1;
  }
  r_buf_read_at(
      bit->magick, image, magick,
      ts); // may oobread while ( types_size < second ) { stream = r_utf8_decode
           // ( magick + types_size - image , second - types_size , NULL ) ; if
           // ( ! stream ) { types_size ++ ; continue ; } if ( min_offset ==
           // R_STRING_TYPE_DETECT ) { char * e = ( char * ) magick + types_size
           // + stream - image ; if ( ( second - types_size ) > 5 + stream ) {
           // bool properties = ( types_size + stream + 2 < second ) && ( ! e [
           // 0 ] && ! e [ 1 ] && ! e [ 2 ] && e [ 3 ] && ! e [ 4 ] ) ; if (
           // properties ) { file_size = R_STRING_TYPE_WIDE32 ; } else { bool
           // endp = types_size + stream + 2 < second && ! e [ 0 ] && e [ 1 ] &&
           // ! e [ 2 ] ; file_size = endp ? R_STRING_TYPE_WIDE :
           // R_STRING_TYPE_ASCII ; } } else { file_size = R_STRING_TYPE_ASCII ;
           // } } else { file_size = min_offset ; } error = 0 ; old_bit_depth =
           // types_size ; /* Eat a whole C string */ for ( stream = compression
           // = 0 ; compression < sizeof ( col ) - 3 && types_size < second ;
           // compression += stream ) { RRune a = { 0 } ; if ( file_size ==
           // R_STRING_TYPE_WIDE32 ) { stream = r_utf32le_decode ( magick +
           // types_size - image , second - types_size , & a ) ; if ( stream ) {
           // stream = 4 ; } } else if ( file_size == R_STRING_TYPE_WIDE ) {
           // stream = r_utf16le_decode ( magick + types_size - image , second -
           // types_size , & a ) ; if ( stream == 1 ) { stream = 2 ; } } else {
           // stream = r_utf8_decode ( magick + types_size - image , second -
           // types_size , & a ) ; if ( stream > 1 ) { file_size =
           // R_STRING_TYPE_UTF8 ; } } /* Invalid sequence detected */ if ( !
           // stream ) { types_size ++ ; break ; } types_size += stream ; if (
           // r_isprint ( a ) && a != '\\' ) { if ( file_size ==
           // R_STRING_TYPE_WIDE32 ) { if ( a == 0xff ) { a = 0 ; } } stream =
           // r_utf8_encode ( & col [ compression ] , a ) ; error ++ ; /* Print
           // the escape code */ } else if ( a && a < 0x100 && strchr (
           // "\b\v\f\n\r\t\a\033\\" , ( char ) a ) ) { if ( ( compression + 32
           // ) < sizeof ( col ) && a < 93 ) { col [ compression + 0 ] = '\\' ;
           // col [ compression + 1 ] = "       abtnvfr             e  " " " "
           // " "  \\" [ a ] ; } else { // string too long break ; } stream = 2
           // ; error ++ ; } else { /* \0 marks the end of C-strings */ break ;
           // } } col [ compression ++ ] = '\0' ; if ( error >= width ) { if (
           // file_size == R_STRING_TYPE_ASCII ) { // reduce false positives int
           // rest ; for ( rest = 0 ; rest < compression ; rest ++ ) { char q =
           // col [ rest ] ; if ( q != '\n' && q != '\r' && q != '\t' ) { if ( !
           // IS_PRINTABLE ( col [ rest ] ) ) { continue ; } } } } RBinString *
           // name = R_NEW0 ( RBinString ) ; if ( ! name ) { break ; } name ->
           // min_offset = file_size ; name -> length = error ; name -> size =
           // types_size - old_bit_depth ; name -> ordinal = tmp2 ++ ; // TODO:
           // move into adjust_offset switch ( file_size ) { case
           // R_STRING_TYPE_WIDE : if ( old_bit_depth - image > 1 ) { const ut8
           // * success = magick + old_bit_depth - 2 - image ; if ( success [ 0
           // ] == 0xff && success [ 1 ] == 0xfe ) { old_bit_depth -= 2 ; //
           // \xff\xfe } } break ; case R_STRING_TYPE_WIDE32 : if (
           // old_bit_depth - image > 3 ) { const ut8 * success = magick +
           // old_bit_depth - 4 - image ; if ( success [ 0 ] == 0xff && success
           // [ 1 ] == 0xfe ) { old_bit_depth -= 4 ; // \xff\xfe\x00\x00 } }
           // break ; } name -> paddr = name -> vaddr = old_bit_depth ; name ->
           // string = r_str_ndup ( ( const char * ) col , compression ) ; if (
           // p ) { r_list_append ( p , name ) ; } else { print_string ( name ,
           // bit ) ; r_bin_string_free ( name ) ; } } } free ( magick ) ;
           // return tmp2 ; }