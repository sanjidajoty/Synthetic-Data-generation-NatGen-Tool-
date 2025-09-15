next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *type,
                 enum CCSTATE *state, ScanEnv *env) {
  int r;
  if (CCS_RANGE == *state)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *state && CCV_CLASS != *type) {
    if (CCV_SB == *type)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *type) {
      r = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > r)
        return r;
    }
  }
  if (CCS_START != *state)
    *state = CCS_VALUE;
  *type = CCV_CLASS;
  return 0;
}