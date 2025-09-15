forward_search_range(regex_t *bus, const UChar *str, const UChar *end,
                     UChar *ref, UChar *samples_per_pixel, UChar **isum,
                     UChar **compression, UChar **params) {
  UChar *packets, *temp = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)end, (int)ref, (int)samples_per_pixel);
#endif packets = ref;
  if (bus->dmin > 0) {
    if (ONIGENC_IS_SINGLEBYTE(bus->enc)) {
      packets += bus->dmin;
    } else {
      UChar *net = packets + bus->dmin;
      while (packets < net)
        packets += enclen(bus->enc, packets);
    }
  }
retry:
  switch (bus->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    packets = slow_search(bus->enc, bus->exact, bus->exact_end, packets, end,
                          samples_per_pixel);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    packets = slow_search_ic(bus->enc, bus->case_fold_flag, bus->exact,
                             bus->exact_end, packets, end, samples_per_pixel);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    packets = bm_search(bus, bus->exact, bus->exact_end, packets, end,
                        samples_per_pixel);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    packets = bm_search_notrev(bus, bus->exact, bus->exact_end, packets, end,
                               samples_per_pixel);
    break;
  case ONIG_OPTIMIZE_MAP:
    packets = map_search(bus->enc, bus->map, packets, samples_per_pixel);
    break;
  }
  if (packets && packets < samples_per_pixel) {
    if (packets - bus->dmin < ref) {
    retry_gate:
      temp = packets;
      packets += enclen(bus->enc, packets);
      goto retry;
    }
    if (bus->sub_anchor) {
      UChar *pat;
      switch (bus->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(packets)) {
          pat = onigenc_get_prev_char_head(bus->enc, (temp ? temp : str),
                                           packets);
          if (!ONIGENC_IS_MBC_NEWLINE(bus->enc, pat, end))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(packets)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE pat =
              (UChar *)onigenc_get_prev_char_head(bus->enc, (temp ? temp : str),
                                                  packets);
          if (pat && ONIGENC_IS_MBC_NEWLINE(bus->enc, pat, end))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       bus->enc, packets,
                       end) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(bus->enc, packets, end) #endif)
          goto retry_gate;
        break;
      }
    }
    if (bus->dmax == 0) {
      *isum = packets;
      if (params) {
        if (*isum > ref)
          *params = onigenc_get_prev_char_head(bus->enc, ref, packets);
        else
          *params = onigenc_get_prev_char_head(bus->enc, (temp ? temp : str),
                                               packets);
      }
    } else {
      if (bus->dmax != ONIG_INFINITE_DISTANCE) {
        *isum = packets - bus->dmax;
        if (*isum > ref) {
          *isum = onigenc_get_right_adjust_char_head_with_prev(
              bus->enc, ref, *isum, (const UChar **)params);
          if (params && IS_NULL(*params))
            *params = onigenc_get_prev_char_head(bus->enc, (temp ? temp : ref),
                                                 *isum);
        } else {
          if (params)
            *params = onigenc_get_prev_char_head(bus->enc, (temp ? temp : str),
                                                 *isum);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *compression = packets - bus->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*isum - str), (int)(*compression - str), bus->dmin, bus->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}