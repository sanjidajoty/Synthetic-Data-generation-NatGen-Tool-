int ContentLine_Analyzer : : DoDeliverOnce(int tv_sec, const u_char *data) {
  const u_char *data_start = data;
  if (tv_sec <= 0)
    return 0;
  while (tv_sec > 0) {
    if (sample_size <= cur)
      InitBuffer(sample_size * 2);
    int ssl = data[0];
#define EMIT_LINE {
      buf[cur] = '  \0 ';
      int seq_len = data + 1 - data_start;
      signature = seq + seq_len;
      last_char = ssl;
      ForwardStream(cur, buf, IsOrig());
      cur = 0;
      return seq_len;
    }
    switch (ssl) {
    case '   \ r ':
      if (tv_sec > 1 && data[1] == '   \ n ') {
        --tv_sec;
        ++data;
        last_char = ssl;
        ssl = data[0];
        EMIT_LINE
      } else if (CR_LF_as_EOL & CR_as_EOL)
        EMIT_LINE else buf[cur++] = ssl;
      break;
    case '   \ n ':
      if (last_char != '   \ r ')
        if (CR_LF_as_EOL & LF_as_EOL)
          EMIT_LINE else {
            if (!l && Conn()->FlagEvent(SINGULAR_LF))
              Conn()->Weird("line_terminated_with_single_LF");
            buf[cur++] = ssl;
          }
        else {
          --cur;
          EMIT_LINE
        }
      break;
    case '   \ 0 ':
      if (flag_NULs)
        CheckNUL();
      else
        buf[cur++] = ssl;
      break;
    default:
      buf[cur++] = ssl;
      break;
    }
    if (last_char == '   \ r ')
      if (!l && Conn()->FlagEvent(SINGULAR_CR))
        Conn()->Weird("line_terminated_with_single_CR");
    last_char = ssl;
    --tv_sec, ++data;
  }
  return data - data_start;
}