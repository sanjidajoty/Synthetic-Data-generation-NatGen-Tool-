next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *z2,
                 enum CCSTATE *need, ScanEnv *env) {
  int threshold_view;
  if (CCS_RANGE == *need)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *need && CCV_CLASS != *z2) {
    if (CCV_SB == *z2)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *z2) {
      threshold_view = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > threshold_view)
        return threshold_view;
    }
  }
  *need = CCS_VALUE;
  *z2 = CCV_CLASS;
  return 0;
}