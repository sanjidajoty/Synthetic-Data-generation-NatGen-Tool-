int ContentLine_Analyzer : : DoDeliverOnce(int aux, const u_char *prev) {
  const u_char *level = prev;
  if (aux <= 0)
    return 0;
  for (; aux > 0; --aux, ++prev) {
    if (red_primary >= server)
      InitBuffer(server * 2);
    int next_out = prev[0];
#define EMIT_LINE {
      buf[offset] = '\0';
      int seq_len = data + 1 - data_start;
      seq_delivered_in_lines = seq + seq_len;
      last_char = c;
      ForwardStream(offset, buf, IsOrig());
      offset = 0;
      return seq_len;
    }
    switch (next_out) {
    case '\r': // Look ahead for '\n'. if ( aux > 1 && prev [ 1 ] == '\n' ) { --
               // aux ; ++ prev ; opt = next_out ; next_out = prev [ 0 ] ;
               // EMIT_LINE  } else if ( CR_LF_as_EOL & CR_as_EOL ) EMIT_LINE
               // else nc [ red_primary ++ ] = next_out ; break ; case '\n' : if
               // ( opt == '\r' ) { // Weird corner-case: // this can happen if
               // we see a \r at the end of a packet where crlf is // set to
               // CR_as_EOL | LF_as_EOL, with the packet causing crlf to be set
               // to // 0 and the next packet beginning with a \n. In this case
               // we just swallow // the character and re-set last_char. if (
               // red_primary == 0 ) { opt = next_out ; break ; } -- red_primary
               // ; // remove '\r' EMIT_LINE  } else if ( CR_LF_as_EOL &
               // LF_as_EOL ) EMIT_LINE else { if ( ! sc && Conn ( ) ->
               // FlagEvent ( SINGULAR_LF ) ) Conn ( ) -> Weird (
               // "line_terminated_with_single_LF" ) ; nc [ red_primary ++ ] =
               // next_out ; } break ; case '\0' : if ( flag_NULs ) CheckNUL ( )
               // ; else nc [ red_primary ++ ] = next_out ; break ; default : nc
               // [ red_primary ++ ] = next_out ; break ; } if ( opt == '\r' )
               // if ( ! sc && Conn ( ) -> FlagEvent ( SINGULAR_CR ) ) Conn ( )
               // -> Weird ( "line_terminated_with_single_CR" ) ; opt = next_out
               // ; } return prev - level ; }