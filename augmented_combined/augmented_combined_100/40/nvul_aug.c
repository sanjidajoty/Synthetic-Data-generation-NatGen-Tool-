next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *options,
                 enum CCSTATE *dst, ScanEnv *env) {
  int context;
  if (CCS_RANGE == *dst)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *dst && CCV_CLASS != *options) {
    if (CCV_SB == *options)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *options) {
      context = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > context)
        return context;
    }
  }
  if (CCS_START != *dst)
    *dst = CCS_VALUE;
  *options = CCV_CLASS;
  return 0;
}