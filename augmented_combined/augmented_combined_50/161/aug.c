next_state_val(CClassNode *cc, OnigCodePoint *vs, OnigCodePoint v, int *old,
               int ptr, enum CCVALTYPE size, enum CCVALTYPE *type,
               enum CCSTATE *start_class, ScanEnv *env) {
  int r;
  switch (*start_class) {
  case CCS_VALUE:
    if (*type != CCV_SB)
      if (CCV_CODE_POINT == *type) {
        r = add_code_range(&(cc->mbuf), env, *vs, *vs);
        if (r < 0)
          return r;
      } else {
        BITSET_SET_BIT(cc->bs, (int)(*vs));
      }
    break;
  case CCS_RANGE:
    if (size == *type) {
      if (CCV_SB == size) {
        if (*vs > 0xff || v > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (v < *vs) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs, (int)v);
      } else {
        r = add_code_range(&(cc->mbuf), env, *vs, v);
        if (r < 0)
          return r;
      }
    } else {
#if 0 if (CCV_CODE_POINT == size && *CCV_SB == type) {
#endif if (*vs > v) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs, (int)(v < 0xff ? v : 0xff));
        r = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*vs, v);
        if (r < 0)
          return r;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *start_class = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *start_class = CCS_VALUE;
    break;
  default:
    break;
  }
  *old = ptr;
  *vs = v;
  *type = size;
  return 0;
}