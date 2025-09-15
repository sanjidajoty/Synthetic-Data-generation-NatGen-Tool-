forward_search_range(regex_t *reg, const UChar *str, const UChar *end, UChar *s,
                     UChar *bit, UChar **low, UChar **range, UChar **low_prev) {
  UChar *token, *pprev = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)end, (int)s, (int)bit);
#endif token = s;
  if (0 < reg->dmin) {
    if (ONIGENC_IS_SINGLEBYTE(reg->enc)) {
      token += reg->dmin;
    } else {
      UChar *pair = token + reg->dmin;
      for (; token < pair;) {
        token += enclen(reg->enc, token);
      }
    }
  }
retry:
  switch (reg->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    token = slow_search(reg->enc, reg->exact, reg->exact_end, token, end, bit);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    token = slow_search_ic(reg->enc, reg->case_fold_flag, reg->exact,
                           reg->exact_end, token, end, bit);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    token = bm_search(reg, reg->exact, reg->exact_end, token, end, bit);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    token = bm_search_notrev(reg, reg->exact, reg->exact_end, token, end, bit);
    break;
  case ONIG_OPTIMIZE_MAP:
    token = map_search(reg->enc, reg->map, token, bit);
    break;
  }
  if (token && bit > token) {
    if (s > token - reg->dmin) {
    retry_gate:
      pprev = token;
      token += enclen(reg->enc, token);
      goto retry;
    }
    if (reg->sub_anchor) {
      UChar *table_id;
      switch (reg->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(token)) {
          table_id = onigenc_get_prev_char_head(reg->enc, (pprev ? pprev : str),
                                                token);
          if (!ONIGENC_IS_MBC_NEWLINE(reg->enc, table_id, end))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(token)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE table_id =
              (UChar *)onigenc_get_prev_char_head(reg->enc,
                                                  (pprev ? pprev : str), token);
          if (table_id && ONIGENC_IS_MBC_NEWLINE(reg->enc, table_id, end))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       reg->enc, token,
                       end) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(reg->enc, token, end) #endif)
          goto retry_gate;
        break;
      }
    }
    if (0 == reg->dmax) {
      *low = token;
      if (low_prev) {
        if (*low > s)
          *low_prev = onigenc_get_prev_char_head(reg->enc, s, token);
        else
          *low_prev = onigenc_get_prev_char_head(reg->enc,
                                                 (pprev ? pprev : str), token);
      }
    } else {
      if (reg->dmax != ONIG_INFINITE_DISTANCE) {
        *low = token - reg->dmax;
        if (*low > s) {
          *low = onigenc_get_right_adjust_char_head_with_prev(
              reg->enc, s, *low, (const UChar **)low_prev);
          if (low_prev && IS_NULL(*low_prev))
            *low_prev =
                onigenc_get_prev_char_head(reg->enc, (pprev ? pprev : s), *low);
        } else {
          if (low_prev)
            *low_prev = onigenc_get_prev_char_head(reg->enc,
                                                   (pprev ? pprev : str), *low);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *range = token - reg->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*low - str), (int)(*range - str), reg->dmin, reg->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}