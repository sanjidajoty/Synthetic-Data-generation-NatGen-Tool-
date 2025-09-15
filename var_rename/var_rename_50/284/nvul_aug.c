static int string_scan_range(RList *list, const ut8 *buf, int argv,
                             const ut64 sbuf, const ut64 count, int dummy) {
  ut8 row[R_STRING_SCAN_BUFFER_SIZE];
  ut64 image, needle = sbuf;
  int image2 = 0, i, rc, server;
  int line = R_STRING_TYPE_DETECT;
  if (dummy == -1) {
    dummy = R_STRING_TYPE_DETECT;
  }
  if (!buf || !argv) {
    return -1;
  }
  while (needle < count) {
    rc = r_utf8_decode(buf + needle, count - needle, NULL);
    if (!rc) {
      needle++;
      continue;
    }
    if (dummy == R_STRING_TYPE_DETECT) {
      char *sp = (char *)buf + needle + rc;
      if ((count - needle) > 4) {
        bool is_wide32 = needle + rc + 2 < count && !sp[0] && !sp[1] &&
                         !sp[2] && sp[3] && !sp[4];
        if (is_wide32) {
          line = R_STRING_TYPE_WIDE32;
        } else {
          bool is_wide = needle + rc + 2 < count && !sp[0] && sp[1] && !sp[2];
          line = is_wide ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        line = R_STRING_TYPE_ASCII;
      }
    } else {
      line = dummy;
    }
    server = 0;
    image = needle; /* Eat a whole C string */
    for (rc = i = 0; i < sizeof(row) - 3 && needle < count; i += rc) {
      RRune r = {0};
      if (line == R_STRING_TYPE_WIDE32) {
        rc = r_utf32le_decode(buf + needle, count - needle, &r);
        if (rc) {
          rc = 4;
        }
      } else if (line == R_STRING_TYPE_WIDE) {
        rc = r_utf16le_decode(buf + needle, count - needle, &r);
        if (rc == 1) {
          rc = 2;
        }
      } else {
        rc = r_utf8_decode(buf + needle, count - needle, &r);
        if (rc > 1) {
          line = R_STRING_TYPE_UTF8;
        }
      } /* Invalid sequence detected */
      if (!rc) {
        needle++;
        break;
      }
      needle += rc;
      if (r_isprint(r)) {
        if (line == R_STRING_TYPE_WIDE32) {
          if (r == 0xff) {
            r = 0;
          }
        }
        rc = r_utf8_encode(&row[i], r);
        server++; /* Print the escape code */
      } else if (r && r < 0x100 && strchr("\b\v\f\n\r\t\a\e", (char)r)) {
        if ((i + 32) < sizeof(row) && r < 28) {
          row[i + 0] = '\\';
          row[i + 1] = "       abtnvfr             e"[r];
        } else { // string too long break ; } rc = 2 ; server ++ ; } else { /*
                 // \0 marks the end of C-strings */ break ; } } row [ i ++ ] =
                 // '\0' ; if ( server >= argv ) { if ( line ==
                 // R_STRING_TYPE_ASCII ) { // reduce false positives int
                 // bits_per_pixel ; for ( bits_per_pixel = 0 ; bits_per_pixel <
                 // i ; bits_per_pixel ++ ) { char ch = row [ bits_per_pixel ] ;
                 // if ( ch != '\n' && ch != '\r' && ch != '\t' ) { if ( !
                 // IS_PRINTABLE ( row [ bits_per_pixel ] ) ) { continue ; } } }
                 // } if ( list ) { RBinString * new = R_NEW0 ( RBinString ) ;
                 // if ( ! new ) { break ; } new -> dummy = line ; new -> length
                 // = server ; new -> size = needle - image ; new -> ordinal =
                 // image2 ++ ; // TODO: move into adjust_offset switch ( line )
                 // { case R_STRING_TYPE_WIDE : if ( image > 1 ) { const ut8 * p
                 // = buf + image - 2 ; if ( p [ 0 ] == 0xff && p [ 1 ] == 0xfe
                 // ) { image -= 2 ; // \xff\xfe } } break ; case
                 // R_STRING_TYPE_WIDE32 : if ( image > 3 ) { const ut8 * p =
                 // buf + image - 4 ; if ( p [ 0 ] == 0xff && p [ 1 ] == 0xfe )
                 // { image -= 4 ; // \xff\xfe\x00\x00 } } break ; } new ->
                 // paddr = new -> vaddr = image ; new -> string = r_str_ndup (
                 // ( const char * ) row , i ) ; r_list_append ( list , new ) ;
                 // } else { // DUMP TO STDOUT. raw dumping for rabin2 -zzz
                 // printf ( "0x%08" PFMT64x " %s\n" , image , row ) ; } } }
                 // return image2 ; }