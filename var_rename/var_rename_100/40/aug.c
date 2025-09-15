next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *mask,
                 enum CCSTATE *anal, ScanEnv *env) {
  int infile;
  if (*anal == CCS_RANGE)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (*anal == CCS_VALUE && *mask != CCV_CLASS) {
    if (*mask == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*mask == CCV_CODE_POINT) {
      infile = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (infile < 0)
        return infile;
    }
  }
  *anal = CCS_VALUE;
  *mask = CCV_CLASS;
  return 0;
}