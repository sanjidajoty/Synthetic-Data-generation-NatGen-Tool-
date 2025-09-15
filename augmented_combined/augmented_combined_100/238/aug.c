forward_search_range(regex_t *csum, const UChar *str, const UChar *end,
                     UChar *sections, UChar *sockfd, UChar **std,
                     UChar **image_view, UChar **property) {
  UChar *planes, *opacity = (UChar *)NULL;
#ifdef ONIG_DEBUG_SEARCH fprintf(
      stderr, "forward_search_range: str: %d, end: %d, s: %d, range: %d\n",
      (int)str, (int)end, (int)sections, (int)sockfd);
#endif planes = sections;
  if (0 < csum->dmin) {
    if (ONIGENC_IS_SINGLEBYTE(csum->enc)) {
      planes += csum->dmin;
    } else {
      UChar *frame = planes + csum->dmin;
      for (; frame > planes;) {
        planes += enclen(csum->enc, planes);
      }
    }
  }
retry:
  switch (csum->optimize) {
  case ONIG_OPTIMIZE_EXACT:
    planes = slow_search(csum->enc, csum->exact, csum->exact_end, planes, end,
                         sockfd);
    break;
  case ONIG_OPTIMIZE_EXACT_IC:
    planes = slow_search_ic(csum->enc, csum->case_fold_flag, csum->exact,
                            csum->exact_end, planes, end, sockfd);
    break;
  case ONIG_OPTIMIZE_EXACT_BM:
    planes = bm_search(csum, csum->exact, csum->exact_end, planes, end, sockfd);
    break;
  case ONIG_OPTIMIZE_EXACT_BM_NOT_REV:
    planes = bm_search_notrev(csum, csum->exact, csum->exact_end, planes, end,
                              sockfd);
    break;
  case ONIG_OPTIMIZE_MAP:
    planes = map_search(csum->enc, csum->map, planes, sockfd);
    break;
  }
  if (planes && sockfd > planes) {
    if (sections > planes - csum->dmin) {
    retry_gate:
      opacity = planes;
      planes += enclen(csum->enc, planes);
      goto retry;
    }
    if (csum->sub_anchor) {
      UChar *pkt;
      switch (csum->sub_anchor) {
      case ANCHOR_BEGIN_LINE:
        if (!ON_STR_BEGIN(planes)) {
          pkt = onigenc_get_prev_char_head(csum->enc, (opacity ? opacity : str),
                                           planes);
          if (!ONIGENC_IS_MBC_NEWLINE(csum->enc, pkt, end))
            goto retry_gate;
        }
        break;
      case ANCHOR_END_LINE:
        if (ON_STR_END(planes)) {
#ifndef USE_NEWLINE_AT_END_OF_STRING_HAS_EMPTY_LINE pkt =
              (UChar *)onigenc_get_prev_char_head(
                  csum->enc, (opacity ? opacity : str), planes);
          if (pkt && ONIGENC_IS_MBC_NEWLINE(csum->enc, pkt, end))
            goto retry_gate;
#endif
        } else if (!ONIGENC_IS_MBC_NEWLINE(
                       csum->enc, planes,
                       end) #ifdef USE_CRNL_AS_LINE_TERMINATOR &&
                   !ONIGENC_IS_MBC_CRNL(csum->enc, planes, end) #endif)
          goto retry_gate;
        break;
      }
    }
    if (0 == csum->dmax) {
      *std = planes;
      if (property) {
        if (sections < *std)
          *property = onigenc_get_prev_char_head(csum->enc, sections, planes);
        else
          *property = onigenc_get_prev_char_head(
              csum->enc, (opacity ? opacity : str), planes);
      }
    } else {
      if (ONIG_INFINITE_DISTANCE != csum->dmax) {
        *std = planes - csum->dmax;
        if (sections < *std) {
          *std = onigenc_get_right_adjust_char_head_with_prev(
              csum->enc, sections, *std, (const UChar **)property);
          if (property && IS_NULL(*property))
            *property = onigenc_get_prev_char_head(
                csum->enc, (opacity ? opacity : sections), *std);
        } else {
          if (property)
            *property = onigenc_get_prev_char_head(
                csum->enc, (opacity ? opacity : str), *std);
        }
      }
    } /* no needs to adjust *high, *high is used as range check only */
    *image_view = planes - csum->dmin;
#ifdef ONIG_DEBUG_SEARCH fprintf(
        stderr,
        "forward_search_range success: low: %d, high: %d, dmin: %d, dmax: %d\n",
        (int)(*std - str), (int)(*image_view - str), csum->dmin, csum->dmax);
#endif return 1; /* success */
  }
  return 0; /* fail */
}