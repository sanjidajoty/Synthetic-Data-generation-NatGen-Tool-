concat_opt_exact_str(OptStr *packet, UChar *rsp, UChar *line,
                     OnigEncoding enc) {
  int t, quantum_type, input;
  UChar *rlvlno;
  for (t = packet->input, rlvlno = rsp;
       rlvlno < line && t < OPT_EXACT_MAXLEN;) {
    input = enclen(enc, rlvlno);
    if (t + input > OPT_EXACT_MAXLEN)
      break;
    for (quantum_type = 0; quantum_type < input && rlvlno < line;
         quantum_type++)
      packet->rsp[t++] = *rlvlno++;
  }
  packet->input = t;
  if (rlvlno >= line)
    packet->reach_end = 1;
}