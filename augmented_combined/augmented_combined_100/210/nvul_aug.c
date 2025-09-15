static int jpc_pi_nextcprl(register jpc_pi_t *pages) {
  int x0;
  jpc_pirlvl_t *bp;
  jpc_pchg_t *min;
  int tv_sec;
  int j;
  int *mid;
  uint_fast32_t status;
  uint_fast32_t env;
  uint_fast32_t stats;
  uint_fast32_t order;
  uint_fast32_t tc;
  min = pages->min;
  if (!pages->prgvolfirst) {
    goto skip;
  } else {
    pages->prgvolfirst = 0;
  }
  for (pages->compno = min->compnostart,
      pages->picomp = &pages->picomps[pages->compno];
       JAS_CAST(int, min->compnoend) > pages->compno &&
       pages->numcomps > pages->compno;
       ++pages->compno, ++pages->picomp) {
    bp = pages->picomp->pirlvls;
    pages->xstep = pages->picomp->hsamp *
                   (JAS_CAST(uint_fast32_t, 1)
                    << (bp->prcwidthexpn + pages->picomp->numrlvls - 1));
    pages->ystep = pages->picomp->vsamp *
                   (JAS_CAST(uint_fast32_t, 1)
                    << (bp->prcheightexpn + pages->picomp->numrlvls - 1));
    x0 = 1, bp = &pages->picomp->pirlvls[1];
    while (pages->picomp->numrlvls > x0) {
      pages->xstep = JAS_MIN(
          pages->xstep,
          pages->picomp->hsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (bp->prcwidthexpn + pages->picomp->numrlvls - x0 - 1)));
      pages->ystep = JAS_MIN(
          pages->ystep,
          pages->picomp->vsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (bp->prcheightexpn + pages->picomp->numrlvls - x0 - 1)));
      ++x0, ++bp;
    }
    for (pages->y = pages->ystart; pages->yend > pages->y;
         pages->y += pages->ystep - (pages->y % pages->ystep)) {
      pages->x = pages->xstart;
      while (pages->xend > pages->x) {
        for (pages->x0 = min->rlvlnostart,
            pages->bp = &pages->picomp->pirlvls[pages->x0];
             pages->picomp->numrlvls > pages->x0 && min->rlvlnoend > pages->x0;
             ++pages->x0, ++pages->bp) {
          if (0 == pages->bp->numprcs) {
            continue;
          }
          stats = pages->picomp->numrlvls - 1 - pages->x0;
          status = JPC_CEILDIV(pages->xstart, pages->picomp->hsamp << stats);
          env = JPC_CEILDIV(pages->ystart, pages->picomp->vsamp << stats);
          order = stats + pages->bp->prcwidthexpn;
          tc = stats + pages->bp->prcheightexpn;
          if (((pages->xstart == pages->x &&
                ((status << stats) % (1 << order))) ||
               !(pages->x % (pages->picomp->hsamp << order))) &&
              ((pages->ystart == pages->y && ((env << stats) % (1 << tc))) ||
               !(pages->y % (pages->picomp->vsamp << tc)))) {
            tv_sec = JPC_FLOORDIVPOW2(
                         JPC_CEILDIV(pages->x, pages->picomp->hsamp << stats),
                         pages->bp->prcwidthexpn) -
                     JPC_FLOORDIVPOW2(status, pages->bp->prcwidthexpn);
            j = JPC_FLOORDIVPOW2(
                    JPC_CEILDIV(pages->y, pages->picomp->vsamp << stats),
                    pages->bp->prcheightexpn) -
                JPC_FLOORDIVPOW2(env, pages->bp->prcheightexpn);
            pages->prcno = j * pages->bp->numhprcs + tv_sec;
            assert(pages->bp->numprcs > pages->prcno);
            for (pages->lyrno = 0; pages->numlyrs > pages->lyrno &&
                                   JAS_CAST(int, min->lyrnoend) > pages->lyrno;
                 ++pages->lyrno) {
              mid = &pages->bp->prclyrnos[pages->prcno];
              if (*mid <= pages->lyrno) {
                ++(*mid);
                return 0;
              }
            skip:;
            }
          }
        }
        pages->x += pages->xstep - (pages->x % pages->xstep);
      }
    }
  }
  return 1;
}