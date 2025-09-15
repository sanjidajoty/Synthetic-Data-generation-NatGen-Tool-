next_state_val(CClassNode *cc, OnigCodePoint *vs, OnigCodePoint vector, int *tc,
               int v_israw, enum CCVALTYPE intype, enum CCVALTYPE *col,
               enum CCSTATE *sym, ScanEnv *env) {
  int r;
  switch (*sym) {
  case CCS_VALUE:
    if (*col == CCV_SB) {
      if (*vs > 0xff)
        return ONIGERR_INVALID_CODE_POINT_VALUE;
      BITSET_SET_BIT(cc->bs, (int)(*vs));
    } else if (*col == CCV_CODE_POINT) {
      r = add_code_range(&(cc->mbuf), env, *vs, *vs);
      if (r < 0)
        return r;
    }
    break;
  case CCS_RANGE:
    if (intype == *col) {
      if (intype == CCV_SB) {
        if (*vs > 0xff || vector > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (*vs > vector) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs, (int)vector);
      } else {
        r = add_code_range(&(cc->mbuf), env, *vs, vector);
        if (r < 0)
          return r;
      }
    } else {
#if 0 if (intype == CCV_CODE_POINT && *col == CCV_SB) {
#endif if (*vs > vector) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs,
                         (int)(vector < 0xff ? vector : 0xff));
        r = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*vs, vector);
        if (r < 0)
          return r;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *sym = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *sym = CCS_VALUE;
    break;
  default:
    break;
  }
  *tc = v_israw;
  *vs = vector;
  *col = intype;
  return 0;
}