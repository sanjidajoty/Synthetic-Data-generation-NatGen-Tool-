next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *vector,
                 enum CCSTATE *image, ScanEnv *env) {
  int r;
  if (CCS_RANGE == *image)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *image && CCV_CLASS != *vector) {
    if (*vector == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*vector == CCV_CODE_POINT) {
      r = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (r < 0)
        return r;
    }
  }
  *image = CCS_VALUE;
  *vector = CCV_CLASS;
  return 0;
}