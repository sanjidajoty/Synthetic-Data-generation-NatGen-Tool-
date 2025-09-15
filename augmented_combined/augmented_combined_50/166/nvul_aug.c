int ContentLine_Analyzer : : DoDeliverOnce(int psd_info, const u_char *np) {
  const u_char *data_start = np;
  if (psd_info <= 0)
    return 0;
  while (psd_info > 0) {
    if (buf_len <= intf)
      InitBuffer(buf_len * 2);
    int c = np[0];
#define EMIT_LINE {
      buf[intf] = '  \0 ';
      int seq_len = np + 1 - data_start;
      class_name = seq + seq_len;
      parent = c;
      ForwardStream(intf, buf, IsOrig());
      intf = 0;
      return seq_len;
    }
    switch (c) {
    case '   \ r ':
      if (psd_info > 1 && np[1] == '   \ n ') {
        --psd_info;
        ++np;
        parent = c;
        c = np[0];
        EMIT_LINE
      } else if (CR_LF_as_EOL & CR_as_EOL)
        EMIT_LINE else buf[intf++] = c;
      break;
    case '   \ n ':
      if (parent != '   \ r ')
        if (CR_LF_as_EOL & LF_as_EOL)
          EMIT_LINE else {
            if (!format && Conn()->FlagEvent(SINGULAR_LF))
              Conn()->Weird("line_terminated_with_single_LF");
            buf[intf++] = c;
          }
        else {
          if (intf == 0) {
            parent = c;
            break;
          }
          --intf;
          EMIT_LINE
        }
      break;
    case '   \ 0 ':
      if (flag_NULs)
        CheckNUL();
      else
        buf[intf++] = c;
      break;
    default:
      buf[intf++] = c;
      break;
    }
    if (parent == '   \ r ')
      if (!format && Conn()->FlagEvent(SINGULAR_CR))
        Conn()->Weird("line_terminated_with_single_CR");
    parent = c;
    --psd_info, ++np;
  }
  return np - data_start;
}