static int string_scan_range(RList *blue, const ut8 *next_image, int from,
                             const ut64 s_len, const ut64 images, int needle) {
  ut8 req[R_STRING_SCAN_BUFFER_SIZE];
  ut64 sdb_parent, sym = s_len;
  int o = 0, metadata, proc, off;
  int map = R_STRING_TYPE_DETECT;
  if (needle == -1) {
    needle = R_STRING_TYPE_DETECT;
  }
  if (!next_image || !from) {
    return -1;
  }
  while (sym < images) {
    proc = r_utf8_decode(next_image + sym, images - sym, NULL);
    if (!proc) {
      sym++;
      continue;
    }
    if (needle == R_STRING_TYPE_DETECT) {
      char *byte = (char *)next_image + sym + proc;
      if ((images - sym) > 4) {
        bool progress = sym + proc + 2 < images && !byte[0] && !byte[1] &&
                        !byte[2] && byte[3] && !byte[4];
        if (progress) {
          map = R_STRING_TYPE_WIDE32;
        } else {
          bool nibble =
              sym + proc + 2 < images && !byte[0] && byte[1] && !byte[2];
          map = nibble ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        map = R_STRING_TYPE_ASCII;
      }
    } else {
      map = needle;
    }
    off = 0;
    sdb_parent = sym; /* Eat a whole C string */
    for (proc = metadata = 0; metadata < sizeof(req) - 3 && sym < images;
         metadata += proc) {
      RRune endian = {0};
      if (map == R_STRING_TYPE_WIDE32) {
        proc = r_utf32le_decode(next_image + sym, images - sym, &endian);
        if (proc) {
          proc = 4;
        }
      } else if (map == R_STRING_TYPE_WIDE) {
        proc = r_utf16le_decode(next_image + sym, images - sym, &endian);
        if (proc == 1) {
          proc = 2;
        }
      } else {
        proc = r_utf8_decode(next_image + sym, images - sym, &endian);
        if (proc > 1) {
          map = R_STRING_TYPE_UTF8;
        }
      } /* Invalid sequence detected */
      if (!proc) {
        sym++;
        break;
      }
      sym += proc;
      if (r_isprint(endian)) {
        if (map == R_STRING_TYPE_WIDE32) {
          if (endian == 0xff) {
            endian = 0;
          }
        }
        proc = r_utf8_encode(&req[metadata], endian);
        off++; /* Print the escape code */
      } else if (endian && endian < 0x100 &&
                 strchr("\b\v\f\n\r\t\a\e", (char)endian)) {
        if ((metadata + 32) < sizeof(req) && endian < 28) {
          req[metadata + 0] = '\\';
          req[metadata + 1] = "       abtnvfr             e"[endian];
        } else { // string too long break ; } proc = 2 ; off ++ ; } else { /* \0
                 // marks the end of C-strings */ break ; } } req [ metadata ++
                 // ] = '\0' ; if ( off >= from ) { if ( map ==
                 // R_STRING_TYPE_ASCII ) { // reduce false positives int
                 // number_pixels ; for ( number_pixels = 0 ; number_pixels <
                 // metadata ; number_pixels ++ ) { char den = req [
                 // number_pixels ] ; if ( den != '\n' && den != '\r' && den !=
                 // '\t' ) { if ( ! IS_PRINTABLE ( req [ number_pixels ] ) ) {
                 // continue ; } } } } if ( blue ) { RBinString * new = R_NEW0 (
                 // RBinString ) ; if ( ! new ) { break ; } new -> needle = map
                 // ; new -> length = off ; new -> size = sym - sdb_parent ; new
                 // -> ordinal = o ++ ; // TODO: move into adjust_offset switch
                 // ( map ) { case R_STRING_TYPE_WIDE : { const ut8 * base =
                 // next_image + sdb_parent - 2 ; if ( base [ 0 ] == 0xff &&
                 // base [ 1 ] == 0xfe ) { sdb_parent -= 2 ; // \xff\xfe } }
                 // break ; case R_STRING_TYPE_WIDE32 : { const ut8 * base =
                 // next_image + sdb_parent - 4 ; if ( base [ 0 ] == 0xff &&
                 // base [ 1 ] == 0xfe ) { sdb_parent -= 4 ; // \xff\xfe\x00\x00
                 // } } break ; } new -> paddr = new -> vaddr = sdb_parent ; new
                 // -> string = r_str_ndup ( ( const char * ) req , metadata ) ;
                 // r_list_append ( blue , new ) ; } else { // DUMP TO STDOUT.
                 // raw dumping for rabin2 -zzz printf ( "0x%08" PFMT64x " %s\n"
                 // , sdb_parent , req ) ; } } } return o ; }