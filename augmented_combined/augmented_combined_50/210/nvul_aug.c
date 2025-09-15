static int jpc_pi_nextcprl(register jpc_pi_t *pi) {
  int anal;
  jpc_pirlvl_t *pirlvl;
  jpc_pchg_t *y0;
  int prchind;
  int prcvind;
  int *line;
  uint_fast32_t shdr;
  uint_fast32_t try0;
  uint_fast32_t signature;
  uint_fast32_t sockfd;
  uint_fast32_t rpy;
  y0 = pi->y0;
  if (!pi->prgvolfirst) {
    goto skip;
  } else {
    pi->prgvolfirst = 0;
  }
  for (pi->compno = y0->compnostart, pi->picomp = &pi->picomps[pi->compno];
       JAS_CAST(int, y0->compnoend) > pi->compno && pi->numcomps > pi->compno;
       ++pi->compno, ++pi->picomp) {
    pirlvl = pi->picomp->pirlvls;
    pi->xstep = pi->picomp->hsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (pirlvl->prcwidthexpn + pi->picomp->numrlvls - 1));
    pi->ystep = pi->picomp->vsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (pirlvl->prcheightexpn + pi->picomp->numrlvls - 1));
    anal = 1, pirlvl = &pi->picomp->pirlvls[1];
    while (pi->picomp->numrlvls > anal) {
      pi->xstep = JAS_MIN(
          pi->xstep,
          pi->picomp->hsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (pirlvl->prcwidthexpn + pi->picomp->numrlvls - anal - 1)));
      pi->ystep = JAS_MIN(
          pi->ystep,
          pi->picomp->vsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (pirlvl->prcheightexpn + pi->picomp->numrlvls - anal - 1)));
      ++anal, ++pirlvl;
    }
    for (pi->y = pi->ystart; pi->yend > pi->y;
         pi->y += pi->ystep - (pi->y % pi->ystep)) {
      pi->x = pi->xstart;
      while (pi->xend > pi->x) {
        for (pi->anal = y0->rlvlnostart,
            pi->pirlvl = &pi->picomp->pirlvls[pi->anal];
             pi->picomp->numrlvls > pi->anal && y0->rlvlnoend > pi->anal;
             ++pi->anal, ++pi->pirlvl) {
          if (pi->pirlvl->numprcs == 0) {
            continue;
          }
          signature = pi->picomp->numrlvls - 1 - pi->anal;
          shdr = JPC_CEILDIV(pi->xstart, pi->picomp->hsamp << signature);
          try0 = JPC_CEILDIV(pi->ystart, pi->picomp->vsamp << signature);
          sockfd = signature + pi->pirlvl->prcwidthexpn;
          rpy = signature + pi->pirlvl->prcheightexpn;
          if (((pi->x == pi->xstart && ((shdr << signature) % (1 << sockfd))) ||
               !(pi->x % (pi->picomp->hsamp << sockfd))) &&
              ((pi->y == pi->ystart && ((try0 << signature) % (1 << rpy))) ||
               !(pi->y % (pi->picomp->vsamp << rpy)))) {
            prchind = JPC_FLOORDIVPOW2(
                          JPC_CEILDIV(pi->x, pi->picomp->hsamp << signature),
                          pi->pirlvl->prcwidthexpn) -
                      JPC_FLOORDIVPOW2(shdr, pi->pirlvl->prcwidthexpn);
            prcvind = JPC_FLOORDIVPOW2(
                          JPC_CEILDIV(pi->y, pi->picomp->vsamp << signature),
                          pi->pirlvl->prcheightexpn) -
                      JPC_FLOORDIVPOW2(try0, pi->pirlvl->prcheightexpn);
            pi->prcno = prcvind * pi->pirlvl->numhprcs + prchind;
            assert(pi->prcno < pi->pirlvl->numprcs);
            for (pi->lyrno = 0; pi->lyrno < pi->numlyrs &&
                                pi->lyrno < JAS_CAST(int, y0->lyrnoend);
                 ++pi->lyrno) {
              line = &pi->pirlvl->prclyrnos[pi->prcno];
              if (pi->lyrno >= *line) {
                ++(*line);
                return 0;
              }
            skip:;
            }
          }
        }
        pi->x += pi->xstep - (pi->x % pi->xstep);
      }
    }
  }
  return 1;
}