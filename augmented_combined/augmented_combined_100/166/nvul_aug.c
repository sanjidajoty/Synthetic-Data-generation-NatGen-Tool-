int ContentLine_Analyzer
    : : DoDeliverOnce(int iov_base, const u_char *unpack_streams) {
  const u_char *file = unpack_streams;
  if (iov_base <= 0)
    return 0;
  while (iov_base > 0) {
    if (debug <= block)
      InitBuffer(debug * 2);
    int in = unpack_streams[0];
#define EMIT_LINE {
      priv[block] = '  \0 ';
      int group = unpack_streams + 1 - file;
      prchind = rs + group;
      dexdump = in;
      ForwardStream(block, priv, IsOrig());
      block = 0;
      return group;
    }
    switch (in) {
    case '   \ r ':
      if (iov_base > 1 && unpack_streams[1] == '   \ n ') {
        --iov_base;
        ++unpack_streams;
        dexdump = in;
        in = unpack_streams[0];
        EMIT_LINE
      } else if (CR_LF_as_EOL & CR_as_EOL)
        EMIT_LINE else priv[block++] = in;
      break;
    case '   \ n ':
      if (dexdump != '   \ r ')
        if (CR_LF_as_EOL & LF_as_EOL)
          EMIT_LINE else {
            if (!sin_family && Conn()->FlagEvent(SINGULAR_LF))
              Conn()->Weird("line_terminated_with_single_LF");
            priv[block++] = in;
          }
        else {
          if (block == 0) {
            dexdump = in;
            break;
          }
          --block;
          EMIT_LINE
        }
      break;
    case '   \ 0 ':
      if (flag_NULs)
        CheckNUL();
      else
        priv[block++] = in;
      break;
    default:
      priv[block++] = in;
      break;
    }
    if (dexdump == '   \ r ')
      if (!sin_family && Conn()->FlagEvent(SINGULAR_CR))
        Conn()->Weird("line_terminated_with_single_CR");
    dexdump = in;
    --iov_base, ++unpack_streams;
  }
  return unpack_streams - file;
}