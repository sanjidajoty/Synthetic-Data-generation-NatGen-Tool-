next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *type,
                 enum CCSTATE *substream, ScanEnv *env) {
  int bu;
  if (CCS_RANGE == *substream)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *substream && CCV_CLASS != *type) {
    if (CCV_SB == *type)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *type) {
      bu = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > bu)
        return bu;
    }
  }
  *substream = CCS_VALUE;
  *type = CCV_CLASS;
  return 0;
}