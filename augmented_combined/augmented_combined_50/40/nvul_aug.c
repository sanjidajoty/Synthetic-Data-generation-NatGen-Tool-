next_state_class(CClassNode *cc, OnigCodePoint *vs, enum CCVALTYPE *hdr,
                 enum CCSTATE *psd_info, ScanEnv *env) {
  int r;
  if (CCS_RANGE == *psd_info)
    return ONIGERR_CHAR_CLASS_VALUE_AT_END_OF_RANGE;
  if (CCS_VALUE == *psd_info && CCV_CLASS != *hdr) {
    if (*hdr == CCV_SB)
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    else if (*hdr == CCV_CODE_POINT) {
      r = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (r < 0)
        return r;
    }
  }
  if (CCS_START != *psd_info)
    *psd_info = CCS_VALUE;
  *hdr = CCV_CLASS;
  return 0;
}