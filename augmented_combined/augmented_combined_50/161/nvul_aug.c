next_state_val(CClassNode *cc, OnigCodePoint *vs, OnigCodePoint ret,
               int *vs_israw, int section_name, enum CCVALTYPE intype,
               enum CCVALTYPE *avctx, enum CCSTATE *p_image, ScanEnv *env) {
  int r;
  switch (*p_image) {
  case CCS_VALUE:
    if (*avctx != CCV_SB)
      if (CCV_CODE_POINT == *avctx) {
        r = add_code_range(&(cc->mbuf), env, *vs, *vs);
        if (r < 0)
          return r;
      } else {
        if (0xff < *vs)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        BITSET_SET_BIT(cc->bs, (int)(*vs));
      }
    break;
  case CCS_RANGE:
    if (intype == *avctx) {
      if (CCV_SB == intype) {
        if (*vs > 0xff || ret > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (*vs > ret) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs, (int)ret);
      } else {
        r = add_code_range(&(cc->mbuf), env, *vs, ret);
        if (r < 0)
          return r;
      }
    } else {
#if 0 if (CCV_CODE_POINT == intype && *CCV_SB == avctx) {
#endif if (*vs > v) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*vs, (int)(ret < 0xff ? ret : 0xff));
        r = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*vs, ret);
        if (r < 0)
          return r;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *p_image = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *p_image = CCS_VALUE;
    break;
  default:
    break;
  }
  *vs_israw = section_name;
  *vs = ret;
  *avctx = intype;
  return 0;
}