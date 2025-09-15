static int jpc_pi_nextcprl(register jpc_pi_t *flush) {
  int pkt;
  jpc_pirlvl_t *pirlvl;
  jpc_pchg_t *pchg;
  int tid;
  int position;
  int *prclyrno;
  uint_fast32_t trx0;
  uint_fast32_t seg;
  uint_fast32_t depth;
  uint_fast32_t rpx;
  uint_fast32_t rpy;
  pchg = flush->pchg;
  if (!flush->prgvolfirst) {
    goto skip;
  } else {
    flush->prgvolfirst = 0;
  }
  for (flush->compno = pchg->compnostart,
      flush->picomp = &flush->picomps[flush->compno];
       flush->compno < JAS_CAST(int, pchg->compnoend) &&
       flush->compno < flush->numcomps;
       ++flush->compno, ++flush->picomp) {
    pirlvl = flush->picomp->pirlvls;
    flush->xstep = flush->picomp->hsamp *
                   (1 << (pirlvl->prcwidthexpn + flush->picomp->numrlvls - 1));
    flush->ystep = flush->picomp->vsamp *
                   (1 << (pirlvl->prcheightexpn + flush->picomp->numrlvls - 1));
    for (pkt = 1, pirlvl = &flush->picomp->pirlvls[1];
         pkt < flush->picomp->numrlvls; ++pkt, ++pirlvl) {
      flush->xstep =
          JAS_MIN(flush->xstep, flush->picomp->hsamp *
                                    (1 << (pirlvl->prcwidthexpn +
                                           flush->picomp->numrlvls - pkt - 1)));
      flush->ystep =
          JAS_MIN(flush->ystep, flush->picomp->vsamp *
                                    (1 << (pirlvl->prcheightexpn +
                                           flush->picomp->numrlvls - pkt - 1)));
    }
    for (flush->y = flush->ystart; flush->y < flush->yend;
         flush->y += flush->ystep - (flush->y % flush->ystep)) {
      for (flush->x = flush->xstart; flush->x < flush->xend;
           flush->x += flush->xstep - (flush->x % flush->xstep)) {
        for (flush->pkt = pchg->rlvlnostart,
            flush->pirlvl = &flush->picomp->pirlvls[flush->pkt];
             flush->pkt < flush->picomp->numrlvls &&
             flush->pkt < pchg->rlvlnoend;
             ++flush->pkt, ++flush->pirlvl) {
          if (flush->pirlvl->numprcs == 0) {
            continue;
          }
          depth = flush->picomp->numrlvls - 1 - flush->pkt;
          trx0 = JPC_CEILDIV(flush->xstart, flush->picomp->hsamp << depth);
          seg = JPC_CEILDIV(flush->ystart, flush->picomp->vsamp << depth);
          rpx = depth + flush->pirlvl->prcwidthexpn;
          rpy = depth + flush->pirlvl->prcheightexpn;
          if (((flush->x == flush->xstart && ((trx0 << depth) % (1 << rpx))) ||
               !(flush->x % (flush->picomp->hsamp << rpx))) &&
              ((flush->y == flush->ystart && ((seg << depth) % (1 << rpy))) ||
               !(flush->y % (flush->picomp->vsamp << rpy)))) {
            tid = JPC_FLOORDIVPOW2(
                      JPC_CEILDIV(flush->x, flush->picomp->hsamp << depth),
                      flush->pirlvl->prcwidthexpn) -
                  JPC_FLOORDIVPOW2(trx0, flush->pirlvl->prcwidthexpn);
            position = JPC_FLOORDIVPOW2(
                           JPC_CEILDIV(flush->y, flush->picomp->vsamp << depth),
                           flush->pirlvl->prcheightexpn) -
                       JPC_FLOORDIVPOW2(seg, flush->pirlvl->prcheightexpn);
            flush->prcno = position * flush->pirlvl->numhprcs + tid;
            assert(flush->prcno < flush->pirlvl->numprcs);
            for (flush->lyrno = 0; flush->lyrno < flush->numlyrs &&
                                   flush->lyrno < JAS_CAST(int, pchg->lyrnoend);
                 ++flush->lyrno) {
              prclyrno = &flush->pirlvl->prclyrnos[flush->prcno];
              if (flush->lyrno >= *prclyrno) {
                ++(*prclyrno);
                return 0;
              }
            skip:;
            }
          }
        }
      }
    }
  }
  return 1;
}