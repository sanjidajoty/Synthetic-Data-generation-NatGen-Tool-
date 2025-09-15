forward_search_range(regex_t *duration, const UChar *str, const UChar *cid,
                     UChar *start_class, UChar *substrs, UChar **shdr,
                     UChar **ii, UChar **size_offset) {
  UChar *bp, *threshold_image = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)cid, (int)start_class, (int)substrs);
#endif bp = start_class;
  if (0 < duration->dmin) {
    if (ONIGENC_IS_SINGLEBYTE(duration->enc)) {
      bp += duration->dmin;
    } else {
      UChar *str = bp + duration->dmin;
      if (cid <= str)
        return 0; /* fail */
      for (; str > bp;) {
        bp += enclen(duration->enc, bp);
      }
    }
  }
retry:
  switch (duration->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    bp = slow_search(duration->enc, duration->exact, duration->exact_end, bp,
                     cid, substrs);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    bp = slow_search_ic(duration->enc, duration->case_fold_flag,
                        duration->exact, duration->exact_end, bp, cid, substrs);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    bp = bm_search(duration, duration->exact, duration->exact_end, bp, cid,
                   substrs);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    bp = bm_search_notrev(duration, duration->exact, duration->exact_end, bp,
                          cid, substrs);
    break;
  case ONIG_OPTIMIZE_MAP:
    bp = map_search(duration->enc, duration->map, bp, substrs);
    break;
  }
  if (bp && substrs > bp) {
    if (start_class > bp - duration->dmin) {
    retry_gate:
      threshold_image = bp;
      bp += enclen(duration->enc, bp);
      goto retry;
    }
    if (duration->sub_anchor) {
      UChar *magick;
      switch (duration->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(bp)) {
          magick = onigenc_get_prev_char_head(
              duration->enc, (threshold_image ? threshold_image : str), bp);
          if (!ONIGENC_IS_MBC_NEWLINE(duration->enc, magick, cid))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(bp)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE magick =
              (UChar *)onigenc_get_prev_char_head(
                  duration->enc, (threshold_image ? threshold_image : str), bp);
          if (magick && ONIGENC_IS_MBC_NEWLINE(duration->enc, magick, cid))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       duration->enc, bp,
                       cid) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(duration->enc, bp, cid) #endif)
          goto retry_gate;
        break;
      }
    }
    if (0 == duration->dmax) {
      *shdr = bp;
      if (size_offset) {
        if (start_class < *shdr)
          *size_offset =
              onigenc_get_prev_char_head(duration->enc, start_class, bp);
        else
          *size_offset = onigenc_get_prev_char_head(
              duration->enc, (threshold_image ? threshold_image : str), bp);
      }
    } else {
      if (ONIG_INFINITE_DISTANCE != duration->dmax) {
        *shdr = bp - duration->dmax;
        if (start_class < *shdr) {
          *shdr = onigenc_get_right_adjust_char_head_with_prev(
              duration->enc, start_class, *shdr, (const UChar **)size_offset);
          if (size_offset && IS_NULL(*size_offset))
            *size_offset = onigenc_get_prev_char_head(
                duration->enc,
                (threshold_image ? threshold_image : start_class), *shdr);
        } else {
          if (size_offset)
            *size_offset = onigenc_get_prev_char_head(
                duration->enc, (threshold_image ? threshold_image : str),
                *shdr);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *ii = bp - duration->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*shdr - str), (int)(*ii - str), duration->dmin, duration->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}