forward_search_range(regex_t *ci, const UChar *str, const UChar *last,
                     UChar *next_image, UChar *read_property, UChar **config,
                     UChar **module, UChar **notification) {
  UChar *run, *expr = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)last, (int)next_image, (int)read_property);
#endif run = next_image;
  if (ci->dmin > 0) {
    if (ONIGENC_IS_SINGLEBYTE(ci->enc)) {
      run += ci->dmin;
    } else {
      UChar *field = run + ci->dmin;
      if (field >= last)
        return 0; /* fail */
      while (run < field)
        run += enclen(ci->enc, run);
    }
  }
retry:
  switch (ci->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    run = slow_search(ci->enc, ci->exact, ci->exact_end, run, last,
                      read_property);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    run = slow_search_ic(ci->enc, ci->case_fold_flag, ci->exact, ci->exact_end,
                         run, last, read_property);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    run = bm_search(ci, ci->exact, ci->exact_end, run, last, read_property);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    run = bm_search_notrev(ci, ci->exact, ci->exact_end, run, last,
                           read_property);
    break;
  case ONIG_OPTIMIZE_MAP:
    run = map_search(ci->enc, ci->map, run, read_property);
    break;
  }
  if (run && run < read_property) {
    if (run - ci->dmin < next_image) {
    retry_gate:
      expr = run;
      run += enclen(ci->enc, run);
      goto retry;
    }
    if (ci->sub_anchor) {
      UChar *needle;
      switch (ci->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(run)) {
          needle =
              onigenc_get_prev_char_head(ci->enc, (expr ? expr : str), run);
          if (!ONIGENC_IS_MBC_NEWLINE(ci->enc, needle, last))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(run)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE needle =
              (UChar *)onigenc_get_prev_char_head(ci->enc, (expr ? expr : str),
                                                  run);
          if (needle && ONIGENC_IS_MBC_NEWLINE(ci->enc, needle, last))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       ci->enc, run, last) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(ci->enc, run, last) #endif)
          goto retry_gate;
        break;
      }
    }
    if (ci->dmax == 0) {
      *config = run;
      if (notification) {
        if (*config > next_image)
          *notification = onigenc_get_prev_char_head(ci->enc, next_image, run);
        else
          *notification =
              onigenc_get_prev_char_head(ci->enc, (expr ? expr : str), run);
      }
    } else {
      if (ci->dmax != ONIG_INFINITE_DISTANCE) {
        *config = run - ci->dmax;
        if (*config > next_image) {
          *config = onigenc_get_right_adjust_char_head_with_prev(
              ci->enc, next_image, *config, (const UChar **)notification);
          if (notification && IS_NULL(*notification))
            *notification = onigenc_get_prev_char_head(
                ci->enc, (expr ? expr : next_image), *config);
        } else {
          if (notification)
            *notification = onigenc_get_prev_char_head(
                ci->enc, (expr ? expr : str), *config);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *module = run - ci->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*config - str), (int)(*module - str), ci->dmin, ci->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}