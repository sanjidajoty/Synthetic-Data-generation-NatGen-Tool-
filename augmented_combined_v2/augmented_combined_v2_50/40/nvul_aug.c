next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *id,
                 enum CCSTATE *state, ScanEnv *env) {
  int l1;
  if (CCS_RANGE == *state)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *state && CCV_CLASS != *id) {
    if (CCV_SB == *id)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *id) {
      l1 = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > l1)
        return l1;
    }
  }
  if (CCS_START != *state)
    *state = CCS_VALUE;
  *id = CCV_CLASS;
  return 0;
}