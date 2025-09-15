next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *scan,
                 enum CCSTATE *im, ScanEnv *env) {
  int entries;
  if (*im == CCS_RANGE)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (*im == CCS_VALUE && *scan != CCV_CLASS) {
    if (*scan == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*scan == CCV_CODE_POINT) {
      entries = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (entries < 0)
        return entries;
    }
  }
  if (*im != CCS_START)
    *im = CCS_VALUE;
  *scan = CCV_CLASS;
  return 0;
}