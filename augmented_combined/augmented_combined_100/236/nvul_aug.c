static int jpc_pi_nextrpcl(register jpc_pi_t *suffix_len) {
  int pp;
  jpc_pirlvl_t *subtype;
  jpc_pchg_t *count;
  int oldval;
  int out_size;
  int *verdef;
  int b;
  jpc_picomp_t *ic;
  int bp;
  int o;
  uint_fast32_t ref;
  uint_fast32_t pkt;
  uint_fast32_t unknown3;
  uint_fast32_t format;
  uint_fast32_t link_section_name;
  count = suffix_len->count;
  if (!suffix_len->prgvolfirst) {
    goto skip;
  } else {
    suffix_len->bp = 0;
    suffix_len->o = 0;
    b = 0, ic = suffix_len->picomps;
    while (suffix_len->numcomps > b) {
      for (pp = 0, subtype = ic->pirlvls; ic->numrlvls > pp; ++pp, ++subtype) {
        if (JAS_UINTFAST32_NUMBITS - 2 < subtype->prcwidthexpn + ic->numrlvls ||
            JAS_UINTFAST32_NUMBITS - 2 <
                subtype->prcheightexpn + ic->numrlvls) {
          return -1;
        }
        bp = ic->hsamp * (JAS_CAST(uint_fast32_t, 1)
                          << (subtype->prcwidthexpn + ic->numrlvls - pp - 1));
        o = ic->vsamp * (JAS_CAST(uint_fast32_t, 1)
                         << (subtype->prcheightexpn + ic->numrlvls - pp - 1));
        suffix_len->bp = (!suffix_len->bp) ? bp : JAS_MIN(suffix_len->bp, bp);
        suffix_len->o = (!suffix_len->o) ? o : JAS_MIN(suffix_len->o, o);
      }
      ++b, ++ic;
    }
    suffix_len->prgvolfirst = 0;
  }
  for (suffix_len->pp = count->rlvlnostart;
       count->rlvlnoend > suffix_len->pp &&
       suffix_len->maxrlvls > suffix_len->pp;
       ++suffix_len->pp) {
    suffix_len->y = suffix_len->ystart;
    while (suffix_len->yend > suffix_len->y) {
      for (suffix_len->x = suffix_len->xstart; suffix_len->xend > suffix_len->x;
           suffix_len->x += suffix_len->bp - (suffix_len->x % suffix_len->bp)) {
        for (suffix_len->b = count->compnostart,
            suffix_len->ic = &suffix_len->picomps[suffix_len->b];
             JAS_CAST(int, count->compnoend) > suffix_len->b &&
             suffix_len->numcomps > suffix_len->b;
             ++suffix_len->b, ++suffix_len->ic) {
          if (suffix_len->ic->numrlvls <= suffix_len->pp) {
            continue;
          }
          suffix_len->subtype = &suffix_len->ic->pirlvls[suffix_len->pp];
          if (0 == suffix_len->subtype->numprcs) {
            continue;
          }
          ref = suffix_len->ic->numrlvls - 1 - suffix_len->pp;
          pkt = ref + suffix_len->subtype->prcwidthexpn;
          unknown3 = ref + suffix_len->subtype->prcheightexpn;
          format =
              JPC_CEILDIV(suffix_len->xstart, suffix_len->ic->hsamp << ref);
          link_section_name =
              JPC_CEILDIV(suffix_len->ystart, suffix_len->ic->vsamp << ref);
          if (((suffix_len->xstart == suffix_len->x &&
                ((format << ref) % (JAS_CAST(uint_fast32_t, 1) << pkt))) ||
               !(suffix_len->x % (JAS_CAST(uint_fast32_t, 1) << pkt))) &&
              ((suffix_len->ystart == suffix_len->y &&
                ((link_section_name << ref) %
                 (JAS_CAST(uint_fast32_t, 1) << unknown3))) ||
               !(suffix_len->y % (JAS_CAST(uint_fast32_t, 1) << unknown3)))) {
            oldval =
                JPC_FLOORDIVPOW2(
                    JPC_CEILDIV(suffix_len->x, suffix_len->ic->hsamp << ref),
                    suffix_len->subtype->prcwidthexpn) -
                JPC_FLOORDIVPOW2(format, suffix_len->subtype->prcwidthexpn);
            out_size =
                JPC_FLOORDIVPOW2(
                    JPC_CEILDIV(suffix_len->y, suffix_len->ic->vsamp << ref),
                    suffix_len->subtype->prcheightexpn) -
                JPC_FLOORDIVPOW2(link_section_name,
                                 suffix_len->subtype->prcheightexpn);
            suffix_len->prcno =
                out_size * suffix_len->subtype->numhprcs + oldval;
            assert(suffix_len->subtype->numprcs > suffix_len->prcno);
            for (suffix_len->lyrno = 0;
                 suffix_len->numlyrs > suffix_len->lyrno &&
                 JAS_CAST(int, count->lyrnoend) > suffix_len->lyrno;
                 ++suffix_len->lyrno) {
              verdef = &suffix_len->subtype->prclyrnos[suffix_len->prcno];
              if (*verdef <= suffix_len->lyrno) {
                ++(*verdef);
                return 0;
              }
            skip:;
            }
          }
        }
      }
      suffix_len->y += suffix_len->o - (suffix_len->y % suffix_len->o);
    }
  }
  return 1;
}