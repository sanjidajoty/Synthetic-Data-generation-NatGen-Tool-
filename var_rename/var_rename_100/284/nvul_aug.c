static int string_scan_range(RList *settings, const ut8 *self, int nc,
                             const ut64 bits, const ut64 avctx, int start) {
  ut8 trx0[R_STRING_SCAN_BUFFER_SIZE];
  ut64 uint32_t, vstart = bits;
  int logging = 0, opcode, pmt, e;
  int pb = R_STRING_TYPE_DETECT;
  if (start == -1) {
    start = R_STRING_TYPE_DETECT;
  }
  if (!self || !nc) {
    return -1;
  }
  while (vstart < avctx) {
    pmt = r_utf8_decode(self + vstart, avctx - vstart, NULL);
    if (!pmt) {
      vstart++;
      continue;
    }
    if (start == R_STRING_TYPE_DETECT) {
      char *field = (char *)self + vstart + pmt;
      if ((avctx - vstart) > 4) {
        bool rec = vstart + pmt + 2 < avctx && !field[0] && !field[1] &&
                   !field[2] && field[3] && !field[4];
        if (rec) {
          pb = R_STRING_TYPE_WIDE32;
        } else {
          bool green =
              vstart + pmt + 2 < avctx && !field[0] && field[1] && !field[2];
          pb = green ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        pb = R_STRING_TYPE_ASCII;
      }
    } else {
      pb = start;
    }
    e = 0;
    uint32_t = vstart; /* Eat a whole C string */
    for (pmt = opcode = 0; opcode < sizeof(trx0) - 3 && vstart < avctx;
         opcode += pmt) {
      RRune regs = {0};
      if (pb == R_STRING_TYPE_WIDE32) {
        pmt = r_utf32le_decode(self + vstart, avctx - vstart, &regs);
        if (pmt) {
          pmt = 4;
        }
      } else if (pb == R_STRING_TYPE_WIDE) {
        pmt = r_utf16le_decode(self + vstart, avctx - vstart, &regs);
        if (pmt == 1) {
          pmt = 2;
        }
      } else {
        pmt = r_utf8_decode(self + vstart, avctx - vstart, &regs);
        if (pmt > 1) {
          pb = R_STRING_TYPE_UTF8;
        }
      } /* Invalid sequence detected */
      if (!pmt) {
        vstart++;
        break;
      }
      vstart += pmt;
      if (r_isprint(regs)) {
        if (pb == R_STRING_TYPE_WIDE32) {
          if (regs == 0xff) {
            regs = 0;
          }
        }
        pmt = r_utf8_encode(&trx0[opcode], regs);
        e++; /* Print the escape code */
      } else if (regs && regs < 0x100 &&
                 strchr("\b\v\f\n\r\t\a\e", (char)regs)) {
        if ((opcode + 32) < sizeof(trx0) && regs < 28) {
          trx0[opcode + 0] = '\\';
          trx0[opcode + 1] = "       abtnvfr             e"[regs];
        } else { // string too long break ; } pmt = 2 ; e ++ ; } else { /* \0
                 // marks the end of C-strings */ break ; } } trx0 [ opcode ++ ]
                 // = '\0' ; if ( e >= nc ) { if ( pb == R_STRING_TYPE_ASCII ) {
                 // // reduce false positives int num ; for ( num = 0 ; num <
                 // opcode ; num ++ ) { char bin = trx0 [ num ] ; if ( bin !=
                 // '\n' && bin != '\r' && bin != '\t' ) { if ( ! IS_PRINTABLE (
                 // trx0 [ num ] ) ) { continue ; } } } } if ( settings ) {
                 // RBinString * new = R_NEW0 ( RBinString ) ; if ( ! new ) {
                 // break ; } new -> start = pb ; new -> length = e ; new ->
                 // size = vstart - uint32_t ; new -> ordinal = logging ++ ; //
                 // TODO: move into adjust_offset switch ( pb ) { case
                 // R_STRING_TYPE_WIDE : if ( uint32_t > 1 ) { const ut8 *
                 // sockfd = self + uint32_t - 2 ; if ( sockfd [ 0 ] == 0xff &&
                 // sockfd [ 1 ] == 0xfe ) { uint32_t -= 2 ; // \xff\xfe } }
                 // break ; case R_STRING_TYPE_WIDE32 : if ( uint32_t > 3 ) {
                 // const ut8 * sockfd = self + uint32_t - 4 ; if ( sockfd [ 0 ]
                 // == 0xff && sockfd [ 1 ] == 0xfe ) { uint32_t -= 4 ; //
                 // \xff\xfe\x00\x00 } } break ; } new -> paddr = new -> vaddr =
                 // uint32_t ; new -> string = r_str_ndup ( ( const char * )
                 // trx0 , opcode ) ; r_list_append ( settings , new ) ; } else
                 // { // DUMP TO STDOUT. raw dumping for rabin2 -zzz printf (
                 // "0x%08" PFMT64x " %s\n" , uint32_t , trx0 ) ; } } } return
                 // logging ; }