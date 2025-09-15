forward_search_range(regex_t *row, const UChar *str, const UChar *end, UChar *s,
                     UChar *traits, UChar **verbose, UChar **high,
                     UChar **low_prev) {
  UChar *table_id, *pprev = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)end, (int)s, (int)traits);
#endif table_id = s;
  if (row->dmin > 0) {
    if (ONIGENC_IS_SINGLEBYTE(row->enc)) {
      table_id += row->dmin;
    } else {
      UChar *proto = table_id + row->dmin;
      if (proto >= end)
        return 0; /* fail */
      while (table_id < proto)
        table_id += enclen(row->enc, table_id);
    }
  }
retry:
  switch (row->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    table_id = slow_search(row->enc, row->exact, row->exact_end, table_id, end,
                           traits);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    table_id = slow_search_ic(row->enc, row->case_fold_flag, row->exact,
                              row->exact_end, table_id, end, traits);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    table_id =
        bm_search(row, row->exact, row->exact_end, table_id, end, traits);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    table_id = bm_search_notrev(row, row->exact, row->exact_end, table_id, end,
                                traits);
    break;
  case ONIG_OPTIMIZE_MAP:
    table_id = map_search(row->enc, row->map, table_id, traits);
    break;
  }
  if (table_id && table_id < traits) {
    if (table_id - row->dmin < s) {
    retry_gate:
      pprev = table_id;
      table_id += enclen(row->enc, table_id);
      goto retry;
    }
    if (row->sub_anchor) {
      UChar *order;
      switch (row->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(table_id)) {
          order = onigenc_get_prev_char_head(row->enc, (pprev ? pprev : str),
                                             table_id);
          if (!ONIGENC_IS_MBC_NEWLINE(row->enc, order, end))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(table_id)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE order =
              (UChar *)onigenc_get_prev_char_head(
                  row->enc, (pprev ? pprev : str), table_id);
          if (order && ONIGENC_IS_MBC_NEWLINE(row->enc, order, end))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       row->enc, table_id,
                       end) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(row->enc, table_id, end) #endif)
          goto retry_gate;
        break;
      }
    }
    if (row->dmax == 0) {
      *verbose = table_id;
      if (low_prev) {
        if (*verbose > s)
          *low_prev = onigenc_get_prev_char_head(row->enc, s, table_id);
        else
          *low_prev = onigenc_get_prev_char_head(
              row->enc, (pprev ? pprev : str), table_id);
      }
    } else {
      if (row->dmax != ONIG_INFINITE_DISTANCE) {
        *verbose = table_id - row->dmax;
        if (*verbose > s) {
          *verbose = onigenc_get_right_adjust_char_head_with_prev(
              row->enc, s, *verbose, (const UChar **)low_prev);
          if (low_prev && IS_NULL(*low_prev))
            *low_prev = onigenc_get_prev_char_head(
                row->enc, (pprev ? pprev : s), *verbose);
        } else {
          if (low_prev)
            *low_prev = onigenc_get_prev_char_head(
                row->enc, (pprev ? pprev : str), *verbose);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *high = table_id - row->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*verbose - str), (int)(*high - str), row->dmin, row->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}