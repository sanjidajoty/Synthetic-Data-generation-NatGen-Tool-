next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *nc,
                 enum CCSTATE *state, ScanEnv *env) {
  int psd_info;
  if (*state == CCS_RANGE)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (*state == CCS_VALUE && *nc != CCV_CLASS) {
    if (*nc == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*nc == CCV_CODE_POINT) {
      psd_info = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (psd_info < 0)
        return psd_info;
    }
  }
  *state = CCS_VALUE;
  *nc = CCV_CLASS;
  return 0;
}