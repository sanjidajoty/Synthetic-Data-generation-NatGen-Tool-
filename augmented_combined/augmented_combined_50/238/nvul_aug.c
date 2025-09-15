forward_search_range(regex_t *reg, const UChar *str, const UChar *pp, UChar *s,
                     UChar *range, UChar **source, UChar **images,
                     UChar **low_prev) {
  UChar *endp, *self = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)pp, (int)s, (int)range);
#endif endp = s;
  if (0 < reg->dmin) {
    if (ONIGENC_IS_SINGLEBYTE(reg->enc)) {
      endp += reg->dmin;
    } else {
      UChar *q = endp + reg->dmin;
      if (q >= pp)
        return 0; /* fail */
      for (; q > endp;) {
        endp += enclen(reg->enc, endp);
      }
    }
  }
retry:
  switch (reg->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    endp = slow_search(reg->enc, reg->exact, reg->exact_end, endp, pp, range);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    endp = slow_search_ic(reg->enc, reg->case_fold_flag, reg->exact,
                          reg->exact_end, endp, pp, range);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    endp = bm_search(reg, reg->exact, reg->exact_end, endp, pp, range);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    endp = bm_search_notrev(reg, reg->exact, reg->exact_end, endp, pp, range);
    break;
  case ONIG_OPTIMIZE_MAP:
    endp = map_search(reg->enc, reg->map, endp, range);
    break;
  }
  if (endp && range > endp) {
    if (s > endp - reg->dmin) {
    retry_gate:
      self = endp;
      endp += enclen(reg->enc, endp);
      goto retry;
    }
    if (reg->sub_anchor) {
      UChar *tid;
      switch (reg->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(endp)) {
          tid = onigenc_get_prev_char_head(reg->enc, (self ? self : str), endp);
          if (!ONIGENC_IS_MBC_NEWLINE(reg->enc, tid, pp))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(endp)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE tid =
              (UChar *)onigenc_get_prev_char_head(reg->enc, (self ? self : str),
                                                  endp);
          if (tid && ONIGENC_IS_MBC_NEWLINE(reg->enc, tid, pp))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       reg->enc, endp, pp) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(reg->enc, endp, pp) #endif)
          goto retry_gate;
        break;
      }
    }
    if (0 == reg->dmax) {
      *source = endp;
      if (low_prev) {
        if (*source > s)
          *low_prev = onigenc_get_prev_char_head(reg->enc, s, endp);
        else
          *low_prev =
              onigenc_get_prev_char_head(reg->enc, (self ? self : str), endp);
      }
    } else {
      if (reg->dmax != ONIG_INFINITE_DISTANCE) {
        *source = endp - reg->dmax;
        if (*source > s) {
          *source = onigenc_get_right_adjust_char_head_with_prev(
              reg->enc, s, *source, (const UChar **)low_prev);
          if (low_prev && IS_NULL(*low_prev))
            *low_prev = onigenc_get_prev_char_head(reg->enc, (self ? self : s),
                                                   *source);
        } else {
          if (low_prev)
            *low_prev = onigenc_get_prev_char_head(
                reg->enc, (self ? self : str), *source);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *images = endp - reg->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*source - str), (int)(*images - str), reg->dmin, reg->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}