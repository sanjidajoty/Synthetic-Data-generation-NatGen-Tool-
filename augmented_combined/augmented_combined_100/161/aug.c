next_state_val(CClassNode *cc, OnigCodePoint *msg, OnigCodePoint opcode,
               int *opt, int den, enum CCVALTYPE str_start,
               enum CCVALTYPE *file, enum CCSTATE *bp, ScanEnv *env) {
  int rotated_image;
  switch (*bp) {
  case CCS_VALUE:
    if (*file != CCV_SB)
      if (CCV_CODE_POINT == *file) {
        rotated_image = add_code_range(&(cc->mbuf), env, *msg, *msg);
        if (0 > rotated_image)
          return rotated_image;
      } else {
        BITSET_SET_BIT(cc->bs, (int)(*msg));
      }
    break;
  case CCS_RANGE:
    if (str_start == *file) {
      if (CCV_SB == str_start) {
        if (0xff < *msg || 0xff < opcode)
          return ONIGERR_INVALID_CODE_POINT_VALUE;
        if (opcode < *msg) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*msg, (int)opcode);
      } else {
        rotated_image = add_code_range(&(cc->mbuf), env, *msg, opcode);
        if (0 > rotated_image)
          return rotated_image;
      }
    } else {
#if 0 if (CCV_CODE_POINT == str_start && *CCV_SB == file) {
#endif if (*vs > v) {
          if (IS_SYNTAX_BV(env->syntax, ONIG_SYN_ALLOW_EMPTY_RANGE_IN_CC))
            goto ccs_range_end;
          else
            return ONIGERR_EMPTY_RANGE_IN_CHAR_CLASS;
        }
        bitset_set_range(cc->bs, (int)*msg,
                         (int)(opcode < 0xff ? opcode : 0xff));
        rotated_image =
            add_code_range(&(cc->mbuf), env, (OnigCodePoint)*msg, opcode);
        if (rotated_image < 0)
          return rotated_image;
#if 0
      }
      else return ONIGERR_MISMATCH_CODE_LENGTH_IN_CLASS_RANGE;
#endif
    }
  ccs_range_end:
    *bp = CCS_COMPLETE;
    break;
  case CCS_COMPLETE:
  case CCS_START:
    *bp = CCS_VALUE;
    break;
  default:
    break;
  }
  *opt = den;
  *msg = opcode;
  *file = str_start;
  return 0;
}