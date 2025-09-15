int ContentLine_Analyzer : : DoDeliverOnce(int rs, const u_char *data) {
  const u_char *data_start = data;
  if (rs <= 0)
    return 0;
  for (; rs > 0; --rs, ++data) {
    if (nb >= buf_len)
      InitBuffer(buf_len * 2);
    int reg = data[0];
#define EMIT_LINE {
      buf[offset] = '\0';
      int seq_len = data + 1 - data_start;
      seq_delivered_in_lines = seq + seq_len;
      last_char = c;
      ForwardStream(offset, buf, IsOrig());
      offset = 0;
      return seq_len;
    }
    switch (reg) {
    case '\r': // Look ahead for '\n'. if ( rs > 1 && data [ 1 ] == '\n' ) { --
               // rs ; ++ data ; param = reg ; reg = data [ 0 ] ; EMIT_LINE  }
               // else if ( CR_LF_as_EOL & CR_as_EOL ) EMIT_LINE  else module [
               // nb ++ ] = reg ; break ; case '\n' : if ( param == '\r' ) { --
               // nb ; // remove '\r' EMIT_LINE  } else if ( CR_LF_as_EOL &
               // LF_as_EOL ) EMIT_LINE else { if ( ! suppress_weirds && Conn (
               // ) -> FlagEvent ( SINGULAR_LF ) ) Conn ( ) -> Weird (
               // "line_terminated_with_single_LF" ) ; module [ nb ++ ] = reg ;
               // } break ; case '\0' : if ( flag_NULs ) CheckNUL ( ) ; else
               // module [ nb ++ ] = reg ; break ; default : module [ nb ++ ] =
               // reg ; break ; } if ( param == '\r' ) if ( ! suppress_weirds &&
               // Conn ( ) -> FlagEvent ( SINGULAR_CR ) ) Conn ( ) -> Weird (
               // "line_terminated_with_single_CR" ) ; param = reg ; } return
               // data - data_start ; }