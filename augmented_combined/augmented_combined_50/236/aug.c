static int jpc_pi_nextrpcl(register jpc_pi_t *flush) {
  int s_addr;
  jpc_pirlvl_t *pirlvl;
  jpc_pchg_t *i;
  int next_in;
  int prcvind;
  int *section_name;
  int suffix_len;
  jpc_picomp_t *opt;
  int xstep;
  int ystep;
  uint_fast32_t r;
  uint_fast32_t rpx;
  uint_fast32_t rpy;
  uint_fast32_t bus;
  uint_fast32_t try0;
  i = flush->i;
  if (!flush->prgvolfirst) {
    goto skip;
  } else {
    flush->xstep = 0;
    flush->ystep = 0;
    suffix_len = 0, opt = flush->picomps;
    while (flush->numcomps > suffix_len) {
      for (s_addr = 0, pirlvl = opt->pirlvls; opt->numrlvls > s_addr;
           ++s_addr, ++pirlvl) {
        if (JAS_UINTFAST32_NUMBITS - 2 <
                pirlvl->prcwidthexpn + flush->opt->numrlvls ||
            pirlvl->prcheightexpn + flush->opt->numrlvls >
                JAS_UINTFAST32_NUMBITS - 2) {
          return -1;
        }
        xstep = opt->hsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (pirlvl->prcwidthexpn + opt->numrlvls - s_addr - 1));
        ystep = opt->vsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (pirlvl->prcheightexpn + opt->numrlvls - s_addr - 1));
        flush->xstep = (!flush->xstep) ? xstep : JAS_MIN(flush->xstep, xstep);
        flush->ystep = (!flush->ystep) ? ystep : JAS_MIN(flush->ystep, ystep);
      }
      ++suffix_len, ++opt;
    }
    flush->prgvolfirst = 0;
  }
  flush->s_addr = i->rlvlnostart;
  while (i->rlvlnoend > flush->s_addr && flush->maxrlvls > flush->s_addr) {
    for (flush->y = flush->ystart; flush->yend > flush->y;
         flush->y += flush->ystep - (flush->y % flush->ystep)) {
      for (flush->x = flush->xstart; flush->xend > flush->x;
           flush->x += flush->xstep - (flush->x % flush->xstep)) {
        for (flush->suffix_len = i->compnostart,
            flush->opt = &flush->picomps[flush->suffix_len];
             JAS_CAST(int, i->compnoend) > flush->suffix_len &&
             flush->numcomps > flush->suffix_len;
             ++flush->suffix_len, ++flush->opt) {
          if (flush->s_addr >= flush->opt->numrlvls) {
            continue;
          }
          flush->pirlvl = &flush->opt->pirlvls[flush->s_addr];
          if (flush->pirlvl->numprcs == 0) {
            continue;
          }
          r = flush->opt->numrlvls - 1 - flush->s_addr;
          rpx = r + flush->pirlvl->prcwidthexpn;
          rpy = r + flush->pirlvl->prcheightexpn;
          bus = JPC_CEILDIV(flush->xstart, flush->opt->hsamp << r);
          try0 = JPC_CEILDIV(flush->ystart, flush->opt->vsamp << r);
          if (((flush->x == flush->xstart &&
                ((bus << r) % (JAS_CAST(uint_fast32_t, 1) << rpx))) ||
               !(flush->x % (JAS_CAST(uint_fast32_t, 1) << rpx))) &&
              ((flush->y == flush->ystart &&
                ((try0 << r) % (JAS_CAST(uint_fast32_t, 1) << rpy))) ||
               !(flush->y % (JAS_CAST(uint_fast32_t, 1) << rpy)))) {
            next_in =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(flush->x, flush->opt->hsamp << r),
                                 flush->pirlvl->prcwidthexpn) -
                JPC_FLOORDIVPOW2(bus, flush->pirlvl->prcwidthexpn);
            prcvind =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(flush->y, flush->opt->vsamp << r),
                                 flush->pirlvl->prcheightexpn) -
                JPC_FLOORDIVPOW2(try0, flush->pirlvl->prcheightexpn);
            flush->prcno = prcvind * flush->pirlvl->numhprcs + next_in;
            assert(flush->prcno < flush->pirlvl->numprcs);
            for (flush->lyrno = 0; flush->lyrno < flush->numlyrs &&
                                   flush->lyrno < JAS_CAST(int, i->lyrnoend);
                 ++flush->lyrno) {
              section_name = &flush->pirlvl->prclyrnos[flush->prcno];
              if (flush->lyrno >= *section_name) {
                ++(*section_name);
                return 0;
              }
            skip:;
            }
          }
        }
      }
    }
    ++flush->s_addr;
  }
  return 1;
}