next_state_val(CClassNode *cc, OnigCodePoint *node, OnigCodePoint pi,
               int *timestamp, int cmd, enum CCVALTYPE context,
               enum CCVALTYPE *next_image, enum CCSTATE *zfree, ScanEnv *env) {
  int method;
  switch (*zfree) {
  case CCS_VALUE:
    if (*next_image == CCV_SB) {
      if (*node > 0xff)
        return ONIGERR_INVALID_CODE_POINT_VALUE;
      BITSET_SET_BIT(cc->bs, (int)(*node));
    } else if (*next_image == CCV_CODE_POINT) {
      method = add_code_range(&(cc->mbuf), env, *node, *node);
      if (method < 0)
        return method;
    }
    break;
  case CCS_RANGE:
    if (context == *next_image) {
      if (context == CCV_SB) {
        if (*node > 0xff || pi > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (*node > pi) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*node, (int)pi);
      } else {
        method = add_code_range(&(cc->mbuf), env, *node, pi);
        if (method < 0)
          return method;
      }
    } else {
#if 0 if (context == CCV_CODE_POINT && *next_image == CCV_SB) {
#endif if (*node > pi) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*node, (int)(pi < 0xff ? pi : 0xff));
        method = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*node, pi);
        if (method < 0)
          return method;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *zfree = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *zfree = CCS_VALUE;
    break;
  default:
    break;
  }
  *timestamp = cmd;
  *node = pi;
  *next_image = context;
  return 0;
}