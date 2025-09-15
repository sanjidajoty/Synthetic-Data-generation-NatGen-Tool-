next_state_val(CClassNode *cc, OnigCodePoint *shift, OnigCodePoint sym,
               int *bytes, int list, enum CCVALTYPE from, enum CCVALTYPE *sock,
               enum CCSTATE *state, ScanEnv *env) {
  int mrb;
  switch (*state) {
  case CCS_VALUE:
    if (*sock != CCV_SB)
      if (CCV_CODE_POINT == *sock) {
        mrb = add_code_range(&(cc->mbuf), env, *shift, *shift);
        if (0 > mrb)
          return mrb;
      } else {
        if (0xff < *shift)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        BITSET_SET_BIT(cc->bs, (int)(*shift));
      }
    break;
  case CCS_RANGE:
    if (from == *sock) {
      if (CCV_SB == from) {
        if (0xff < *shift || 0xff < sym)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (sym < *shift) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*shift, (int)sym);
      } else {
        mrb = add_code_range(&(cc->mbuf), env, *shift, sym);
        if (0 > mrb)
          return mrb;
      }
    } else {
#if 0 if (CCV_CODE_POINT == from && *CCV_SB == sock) {
#endif if (*vs > v) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*shift, (int)(sym < 0xff ? sym : 0xff));
        mrb = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*shift, sym);
        if (mrb < 0)
          return mrb;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *state = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *state = CCS_VALUE;
    break;
  default:
    break;
  }
  *bytes = list;
  *shift = sym;
  *sock = from;
  return 0;
}