next_state_val(CClassNode *cc, OnigCodePoint *user_nodemask,
               OnigCodePoint tv_sec, int *len, int off, enum CCVALTYPE entries,
               enum CCVALTYPE *resp_buftype, enum CCSTATE *t2, ScanEnv *env) {
  int nibble;
  switch (*t2) {
  case CCS_VALUE:
    if (*resp_buftype == CCV_SB) {
      BITSET_SET_BIT(cc->bs, (int)(*user_nodemask));
    } else if (*resp_buftype == CCV_CODE_POINT) {
      nibble = add_code_range(&(cc->mbuf), env, *user_nodemask, *user_nodemask);
      if (nibble < 0)
        return nibble;
    }
    break;
  case CCS_RANGE:
    if (entries == *resp_buftype) {
      if (entries == CCV_SB) {
        if (*user_nodemask > 0xff || tv_sec > 0xff)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (*user_nodemask > tv_sec) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*user_nodemask, (int)tv_sec);
      } else {
        nibble = add_code_range(&(cc->mbuf), env, *user_nodemask, tv_sec);
        if (nibble < 0)
          return nibble;
      }
    } else {
#if 0 if (entries == CCV_CODE_POINT && *resp_buftype == CCV_SB) {
#endif if (*user_nodemask > tv_sec) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*user_nodemask,
                         (int)(tv_sec < 0xff ? tv_sec : 0xff));
        nibble = add_code_range(&(cc->mbuf), env, (OnigCodePoint)*user_nodemask,
                                tv_sec);
        if (nibble < 0)
          return nibble;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *t2 = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *t2 = CCS_VALUE;
    break;
  default:
    break;
  }
  *len = off;
  *user_nodemask = tv_sec;
  *resp_buftype = entries;
  return 0;
}