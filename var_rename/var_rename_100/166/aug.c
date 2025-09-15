int ContentLine_Analyzer : : DoDeliverOnce(int magic, const u_char *t) {
  const u_char *pdev = t;
  if (magic <= 0)
    return 0;
  for (; magic > 0; --magic, ++t) {
    if (text >= prcvind)
      InitBuffer(prcvind * 2);
    int np = t[0];
#define EMIT_LINE {
      buf[offset] = '\0';
      int seq_len = data + 1 - data_start;
      seq_delivered_in_lines = seq + seq_len;
      last_char = c;
      ForwardStream(offset, buf, IsOrig());
      offset = 0;
      return seq_len;
    }
    switch (np) {
    case '\r': // Look ahead for '\n'. if ( magic > 1 && t [ 1 ] == '\n' ) { --
               // magic ; ++ t ; marker = np ; np = t [ 0 ] ; EMIT_LINE  } else
               // if ( CR_LF_as_EOL & CR_as_EOL ) EMIT_LINE  else port [ text ++
               // ] = np ; break ; case '\n' : if ( marker == '\r' ) { -- text ;
               // // remove '\r' EMIT_LINE  } else if ( CR_LF_as_EOL & LF_as_EOL
               // ) EMIT_LINE else { if ( ! frame && Conn ( ) -> FlagEvent (
               // SINGULAR_LF ) ) Conn ( ) -> Weird (
               // "line_terminated_with_single_LF" ) ; port [ text ++ ] = np ; }
               // break ; case '\0' : if ( flag_NULs ) CheckNUL ( ) ; else port
               // [ text ++ ] = np ; break ; default : port [ text ++ ] = np ;
               // break ; } if ( marker == '\r' ) if ( ! frame && Conn ( ) ->
               // FlagEvent ( SINGULAR_CR ) ) Conn ( ) -> Weird (
               // "line_terminated_with_single_CR" ) ; marker = np ; } return t
               // - pdev ; }