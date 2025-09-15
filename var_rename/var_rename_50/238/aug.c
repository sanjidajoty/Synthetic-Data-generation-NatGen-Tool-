forward_search_range(regex_t *reg, const UChar *str, const UChar *end,
                     UChar *config, UChar *range, UChar **methods,
                     UChar **offset, UChar **flags) {
  UChar *context, *pprev = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)end, (int)config, (int)range);
#endif context = config;
  if (reg->dmin > 0) {
    if (ONIGENC_IS_SINGLEBYTE(reg->enc)) {
      context += reg->dmin;
    } else {
      UChar *q = context + reg->dmin;
      while (context < q)
        context += enclen(reg->enc, context);
    }
  }
retry:
  switch (reg->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    context =
        slow_search(reg->enc, reg->exact, reg->exact_end, context, end, range);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    context = slow_search_ic(reg->enc, reg->case_fold_flag, reg->exact,
                             reg->exact_end, context, end, range);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    context = bm_search(reg, reg->exact, reg->exact_end, context, end, range);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    context =
        bm_search_notrev(reg, reg->exact, reg->exact_end, context, end, range);
    break;
  case ONIG_OPTIMIZE_MAP:
    context = map_search(reg->enc, reg->map, context, range);
    break;
  }
  if (context && context < range) {
    if (context - reg->dmin < config) {
    retry_gate:
      pprev = context;
      context += enclen(reg->enc, context);
      goto retry;
    }
    if (reg->sub_anchor) {
      UChar *prev;
      switch (reg->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(context)) {
          prev = onigenc_get_prev_char_head(reg->enc, (pprev ? pprev : str),
                                            context);
          if (!ONIGENC_IS_MBC_NEWLINE(reg->enc, prev, end))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(context)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE prev =
              (UChar *)onigenc_get_prev_char_head(
                  reg->enc, (pprev ? pprev : str), context);
          if (prev && ONIGENC_IS_MBC_NEWLINE(reg->enc, prev, end))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       reg->enc, context,
                       end) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(reg->enc, context, end) #endif)
          goto retry_gate;
        break;
      }
    }
    if (reg->dmax == 0) {
      *methods = context;
      if (flags) {
        if (*methods > config)
          *flags = onigenc_get_prev_char_head(reg->enc, config, context);
        else
          *flags = onigenc_get_prev_char_head(reg->enc, (pprev ? pprev : str),
                                              context);
      }
    } else {
      if (reg->dmax != ONIG_INFINITE_DISTANCE) {
        *methods = context - reg->dmax;
        if (*methods > config) {
          *methods = onigenc_get_right_adjust_char_head_with_prev(
              reg->enc, config, *methods, (const UChar **)flags);
          if (flags && IS_NULL(*flags))
            *flags = onigenc_get_prev_char_head(
                reg->enc, (pprev ? pprev : config), *methods);
        } else {
          if (flags)
            *flags = onigenc_get_prev_char_head(reg->enc, (pprev ? pprev : str),
                                                *methods);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *offset = context - reg->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*methods - str), (int)(*offset - str), reg->dmin, reg->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}