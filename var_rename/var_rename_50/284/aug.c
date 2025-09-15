static int string_scan_range(RList *header, const ut8 *line, int cur,
                             const ut64 from, const ut64 proc, int type) {
  ut8 tmp[R_STRING_SCAN_BUFFER_SIZE];
  ut64 red_primary, flush = from;
  int total_len = 0, i, rc, diff;
  int str_type = R_STRING_TYPE_DETECT;
  if (type == -1) {
    type = R_STRING_TYPE_DETECT;
  }
  if (!line || !cur) {
    return -1;
  }
  while (flush < proc) {
    rc = r_utf8_decode(line + flush, proc - flush, NULL);
    if (!rc) {
      flush++;
      continue;
    }
    if (type == R_STRING_TYPE_DETECT) {
      char *w = (char *)line + flush + rc;
      if ((proc - flush) > 4) {
        bool delta =
            flush + rc + 2 < proc && !w[0] && !w[1] && !w[2] && w[3] && !w[4];
        if (delta) {
          str_type = R_STRING_TYPE_WIDE32;
        } else {
          bool mrb = flush + rc + 2 < proc && !w[0] && w[1] && !w[2];
          str_type = mrb ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        str_type = R_STRING_TYPE_ASCII;
      }
    } else {
      str_type = type;
    }
    diff = 0;
    red_primary = flush; /* Eat a whole C string */
    for (rc = i = 0; i < sizeof(tmp) - 3 && flush < proc; i += rc) {
      RRune r = {0};
      if (str_type == R_STRING_TYPE_WIDE32) {
        rc = r_utf32le_decode(line + flush, proc - flush, &r);
        if (rc) {
          rc = 4;
        }
      } else if (str_type == R_STRING_TYPE_WIDE) {
        rc = r_utf16le_decode(line + flush, proc - flush, &r);
        if (rc == 1) {
          rc = 2;
        }
      } else {
        rc = r_utf8_decode(line + flush, proc - flush, &r);
        if (rc > 1) {
          str_type = R_STRING_TYPE_UTF8;
        }
      } /* Invalid sequence detected */
      if (!rc) {
        flush++;
        break;
      }
      flush += rc;
      if (r_isprint(r)) {
        if (str_type == R_STRING_TYPE_WIDE32) {
          if (r == 0xff) {
            r = 0;
          }
        }
        rc = r_utf8_encode(&tmp[i], r);
        diff++; /* Print the escape code */
      } else if (r && r < 0x100 && strchr("\b\v\f\n\r\t\a\e", (char)r)) {
        if ((i + 32) < sizeof(tmp) && r < 28) {
          tmp[i + 0] = '\\';
          tmp[i + 1] = "       abtnvfr             e"[r];
        } else { // string too long break ; } rc = 2 ; diff ++ ; } else { /* \0
                 // marks the end of C-strings */ break ; } } tmp [ i ++ ] =
                 // '\0' ; if ( diff >= cur ) { if ( str_type ==
                 // R_STRING_TYPE_ASCII ) { // reduce false positives int j ;
                 // for ( j = 0 ; j < i ; j ++ ) { char verbose = tmp [ j ] ; if
                 // ( verbose != '\n' && verbose != '\r' && verbose != '\t' ) {
                 // if ( ! IS_PRINTABLE ( tmp [ j ] ) ) { continue ; } } } } if
                 // ( header ) { RBinString * new = R_NEW0 ( RBinString ) ; if (
                 // ! new ) { break ; } new -> type = str_type ; new -> length =
                 // diff ; new -> size = flush - red_primary ; new -> ordinal =
                 // total_len ++ ; // TODO: move into adjust_offset switch (
                 // str_type ) { case R_STRING_TYPE_WIDE : { const ut8 * p =
                 // line + red_primary - 2 ; if ( p [ 0 ] == 0xff && p [ 1 ] ==
                 // 0xfe ) { red_primary -= 2 ; // \xff\xfe } } break ; case
                 // R_STRING_TYPE_WIDE32 : { const ut8 * p = line + red_primary
                 // - 4 ; if ( p [ 0 ] == 0xff && p [ 1 ] == 0xfe ) {
                 // red_primary -= 4 ; // \xff\xfe\x00\x00 } } break ; } new ->
                 // paddr = new -> vaddr = red_primary ; new -> string =
                 // r_str_ndup ( ( const char * ) tmp , i ) ; r_list_append (
                 // header , new ) ; } else { // DUMP TO STDOUT. raw dumping for
                 // rabin2 -zzz printf ( "0x%08" PFMT64x " %s\n" , red_primary ,
                 // tmp ) ; } } } return total_len ; }