static int jpc_pi_nextrpcl(register jpc_pi_t *pi) {
  int entry;
  jpc_pirlvl_t *pirlvl;
  jpc_pchg_t *bpp;
  int module;
  int argv;
  int *prclyrno;
  int client;
  jpc_picomp_t *picomp;
  int xstep;
  int j;
  uint_fast32_t r;
  uint_fast32_t count;
  uint_fast32_t rpy;
  uint_fast32_t class_name;
  uint_fast32_t try0;
  bpp = pi->bpp;
  if (!pi->prgvolfirst) {
    goto skip;
  } else {
    pi->xstep = 0;
    pi->j = 0;
    client = 0, picomp = pi->picomps;
    while (pi->numcomps > client) {
      for (entry = 0, pirlvl = picomp->pirlvls; picomp->numrlvls > entry;
           ++entry, ++pirlvl) {
        if (JAS_UINTFAST32_NUMBITS - 2 <
                pirlvl->prcwidthexpn + picomp->numrlvls ||
            pirlvl->prcheightexpn + picomp->numrlvls >
                JAS_UINTFAST32_NUMBITS - 2) {
          return -1;
        }
        xstep = picomp->hsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (pirlvl->prcwidthexpn + picomp->numrlvls - entry - 1));
        j = picomp->vsamp *
            (JAS_CAST(uint_fast32_t, 1)
             << (pirlvl->prcheightexpn + picomp->numrlvls - entry - 1));
        pi->xstep = (!pi->xstep) ? xstep : JAS_MIN(pi->xstep, xstep);
        pi->j = (!pi->j) ? j : JAS_MIN(pi->j, j);
      }
      ++client, ++picomp;
    }
    pi->prgvolfirst = 0;
  }
  for (pi->entry = bpp->rlvlnostart;
       bpp->rlvlnoend > pi->entry && pi->maxrlvls > pi->entry; ++pi->entry) {
    pi->y = pi->ystart;
    while (pi->yend > pi->y) {
      for (pi->x = pi->xstart; pi->xend > pi->x;
           pi->x += pi->xstep - (pi->x % pi->xstep)) {
        for (pi->client = bpp->compnostart,
            pi->picomp = &pi->picomps[pi->client];
             JAS_CAST(int, bpp->compnoend) > pi->client &&
             pi->numcomps > pi->client;
             ++pi->client, ++pi->picomp) {
          if (pi->entry >= pi->picomp->numrlvls) {
            continue;
          }
          pi->pirlvl = &pi->picomp->pirlvls[pi->entry];
          if (pi->pirlvl->numprcs == 0) {
            continue;
          }
          r = pi->picomp->numrlvls - 1 - pi->entry;
          count = r + pi->pirlvl->prcwidthexpn;
          rpy = r + pi->pirlvl->prcheightexpn;
          class_name = JPC_CEILDIV(pi->xstart, pi->picomp->hsamp << r);
          try0 = JPC_CEILDIV(pi->ystart, pi->picomp->vsamp << r);
          if (((pi->x == pi->xstart &&
                ((class_name << r) % (JAS_CAST(uint_fast32_t, 1) << count))) ||
               !(pi->x % (JAS_CAST(uint_fast32_t, 1) << count))) &&
              ((pi->y == pi->ystart &&
                ((try0 << r) % (JAS_CAST(uint_fast32_t, 1) << rpy))) ||
               !(pi->y % (JAS_CAST(uint_fast32_t, 1) << rpy)))) {
            module =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(pi->x, pi->picomp->hsamp << r),
                                 pi->pirlvl->prcwidthexpn) -
                JPC_FLOORDIVPOW2(class_name, pi->pirlvl->prcwidthexpn);
            argv = JPC_FLOORDIVPOW2(JPC_CEILDIV(pi->y, pi->picomp->vsamp << r),
                                    pi->pirlvl->prcheightexpn) -
                   JPC_FLOORDIVPOW2(try0, pi->pirlvl->prcheightexpn);
            pi->prcno = argv * pi->pirlvl->numhprcs + module;
            assert(pi->prcno < pi->pirlvl->numprcs);
            for (pi->lyrno = 0; pi->lyrno < pi->numlyrs &&
                                pi->lyrno < JAS_CAST(int, bpp->lyrnoend);
                 ++pi->lyrno) {
              prclyrno = &pi->pirlvl->prclyrnos[pi->prcno];
              if (pi->lyrno >= *prclyrno) {
                ++(*prclyrno);
                return 0;
              }
            skip:;
            }
          }
        }
      }
      pi->y += pi->j - (pi->y % pi->j);
    }
  }
  return 1;
}