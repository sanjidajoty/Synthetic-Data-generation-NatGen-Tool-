next_state_val(CClassNode *cc, OnigCodePoint *m, OnigCodePoint mean, int *diff,
               int v_israw, enum CCVALTYPE intype, enum CCVALTYPE *type,
               enum CCSTATE *state, ScanEnv *env) {
  int scan;
  switch (*state) {
  case CCS_VALUE:
    if (*type == CCV_SB) {
      BITSET_SET_BIT(cc->bs, (int)(*m));
    } else if (*type == CCV_CODE_POINT) {
      scan = add_code_range(&(cc->mbuf), env, *m, *m);
      if (scan < 0)
        return scan;
    }
    break;
  case CCS_RANGE:
    if (intype == *type) {
      if (intype == CCV_SB) {
        if (*m > 0xff || mean > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (*m > mean) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*m, (int)mean);
      } else {
        scan = add_code_range(&(cc->mbuf), env, *m, mean);
        if (scan < 0)
          return scan;
      }
    } else {
#if 0 if (intype == CCV_CODE_POINT && *type == CCV_SB) {
#endif if (*m > mean) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*m, (int)(mean < 0xff ? mean : 0xff));
        scan = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*m, mean);
        if (scan < 0)
          return scan;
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
  *diff = v_israw;
  *m = mean;
  *type = intype;
  return 0;
}