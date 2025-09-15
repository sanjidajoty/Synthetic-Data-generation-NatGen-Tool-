int ContentLine_Analyzer : : DoDeliverOnce(int line, const u_char *override) {
  const u_char *fmt = override;
  if (line <= 0)
    return 0;
  while (line > 0) {
    if (pi <= ldblk)
      InitBuffer(pi * 2);
    int s_len = override[0];
#define EMIT_LINE {
      logging[ldblk] = '  \0 ';
      int xid = override + 1 - fmt;
      unknown4 = verbose + xid;
      group = s_len;
      ForwardStream(ldblk, logging, IsOrig());
      ldblk = 0;
      return xid;
    }
    switch (s_len) {
    case '   \ r ':
      if (line > 1 && override[1] == '   \ n ') {
        --line;
        ++override;
        group = s_len;
        s_len = override[0];
        EMIT_LINE
      } else if (CR_LF_as_EOL & CR_as_EOL)
        EMIT_LINE else logging[ldblk++] = s_len;
      break;
    case '   \ n ':
      if (group != '   \ r ')
        if (CR_LF_as_EOL & LF_as_EOL)
          EMIT_LINE else {
            if (!unknown1 && Conn()->FlagEvent(SINGULAR_LF))
              Conn()->Weird("line_terminated_with_single_LF");
            logging[ldblk++] = s_len;
          }
        else {
          --ldblk;
          EMIT_LINE
        }
      break;
    case '   \ 0 ':
      if (flag_NULs)
        CheckNUL();
      else
        logging[ldblk++] = s_len;
      break;
    default:
      logging[ldblk++] = s_len;
      break;
    }
    if (group == '   \ r ')
      if (!unknown1 && Conn()->FlagEvent(SINGULAR_CR))
        Conn()->Weird("line_terminated_with_single_CR");
    group = s_len;
    --line, ++override;
  }
  return override - fmt;
}