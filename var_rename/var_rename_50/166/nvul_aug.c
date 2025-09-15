int ContentLine_Analyzer : : DoDeliverOnce(int len, const u_char *data) {
  const u_char *tmp2 = data;
  if (len <= 0)
    return 0;
  for (; len > 0; --len, ++data) {
    if (handle >= buf_len)
      InitBuffer(buf_len * 2);
    int key = data[0];
#define EMIT_LINE {
      buf[offset] = '\0';
      int seq_len = data + 1 - data_start;
      seq_delivered_in_lines = seq + seq_len;
      last_char = c;
      ForwardStream(offset, buf, IsOrig());
      offset = 0;
      return seq_len;
    }
    switch (key) {
    case '\r': // Look ahead for '\n'. if ( len > 1 && data [ 1 ] == '\n' ) { --
               // len ; ++ data ; last_char = key ; key = data [ 0 ] ; EMIT_LINE
               // } else if ( CR_LF_as_EOL & CR_as_EOL ) EMIT_LINE  else pb [
               // handle ++ ] = key ; break ; case '\n' : if ( last_char == '\r'
               // ) { // Weird corner-case: // this can happen if we see a \r at
               // the end of a packet where crlf is // set to CR_as_EOL |
               // LF_as_EOL, with the packet causing crlf to be set to // 0 and
               // the next packet beginning with a \n. In this case we just
               // swallow // the character and re-set last_char. if ( handle ==
               // 0 ) { last_char = key ; break ; } -- handle ; // remove '\r'
               // EMIT_LINE  } else if ( CR_LF_as_EOL & LF_as_EOL ) EMIT_LINE
               // else { if ( ! u && Conn ( ) -> FlagEvent ( SINGULAR_LF ) )
               // Conn ( ) -> Weird ( "line_terminated_with_single_LF" ) ; pb [
               // handle ++ ] = key ; } break ; case '\0' : if ( flag_NULs )
               // CheckNUL ( ) ; else pb [ handle ++ ] = key ; break ; default :
               // pb [ handle ++ ] = key ; break ; } if ( last_char == '\r' ) if
               // ( ! u && Conn ( ) -> FlagEvent ( SINGULAR_CR ) ) Conn ( ) ->
               // Weird ( "line_terminated_with_single_CR" ) ; last_char = key ;
               // } return data - tmp2 ; }