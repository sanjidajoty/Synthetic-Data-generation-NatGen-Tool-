next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *message,
                 enum CCSTATE *c, ScanEnv *env) {
  int r;
  if (*c == CCS_RANGE)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (*c == CCS_VALUE && *message != CCV_CLASS) {
    if (*message == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*message == CCV_CODE_POINT) {
      r = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (r < 0)
        return r;
    }
  }
  if (*c != CCS_START)
    *c = CCS_VALUE;
  *message = CCV_CLASS;
  return 0;
}