next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *stream,
                 enum CCSTATE *skcipher, ScanEnv *env) {
  int dev;
  if (CCS_RANGE == *skcipher)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *skcipher && CCV_CLASS != *stream) {
    if (CCV_SB == *stream)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (CCV_CODE_POINT == *stream) {
      dev = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (0 > dev)
        return dev;
    }
  }
  *skcipher = CCS_VALUE;
  *stream = CCV_CLASS;
  return 0;
}