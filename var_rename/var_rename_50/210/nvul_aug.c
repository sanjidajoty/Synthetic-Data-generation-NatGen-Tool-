static int jpc_pi_nextcprl(register jpc_pi_t *rm) {
  int rlvlno;
  jpc_pirlvl_t *start_class;
  jpc_pchg_t *pchg;
  int tlen;
  int prcvind;
  int *prclyrno;
  uint_fast32_t trx0;
  uint_fast32_t buf_len;
  uint_fast32_t need;
  uint_fast32_t sv;
  uint_fast32_t rpy;
  pchg = rm->pchg;
  if (!rm->prgvolfirst) {
    goto skip;
  } else {
    rm->prgvolfirst = 0;
  }
  for (rm->compno = pchg->compnostart, rm->picomp = &rm->picomps[rm->compno];
       rm->compno < JAS_CAST(int, pchg->compnoend) && rm->compno < rm->numcomps;
       ++rm->compno, ++rm->picomp) {
    start_class = rm->picomp->pirlvls;
    rm->xstep = rm->picomp->hsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (start_class->prcwidthexpn + rm->picomp->numrlvls - 1));
    rm->ystep = rm->picomp->vsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (start_class->prcheightexpn + rm->picomp->numrlvls - 1));
    for (rlvlno = 1, start_class = &rm->picomp->pirlvls[1];
         rlvlno < rm->picomp->numrlvls; ++rlvlno, ++start_class) {
      rm->xstep =
          JAS_MIN(rm->xstep,
                  rm->picomp->hsamp * (JAS_CAST(uint_fast32_t, 1)
                                       << (start_class->prcwidthexpn +
                                           rm->picomp->numrlvls - rlvlno - 1)));
      rm->ystep =
          JAS_MIN(rm->ystep,
                  rm->picomp->vsamp * (JAS_CAST(uint_fast32_t, 1)
                                       << (start_class->prcheightexpn +
                                           rm->picomp->numrlvls - rlvlno - 1)));
    }
    for (rm->y = rm->ystart; rm->y < rm->yend;
         rm->y += rm->ystep - (rm->y % rm->ystep)) {
      for (rm->x = rm->xstart; rm->x < rm->xend;
           rm->x += rm->xstep - (rm->x % rm->xstep)) {
        for (rm->rlvlno = pchg->rlvlnostart,
            rm->start_class = &rm->picomp->pirlvls[rm->rlvlno];
             rm->rlvlno < rm->picomp->numrlvls && rm->rlvlno < pchg->rlvlnoend;
             ++rm->rlvlno, ++rm->start_class) {
          if (rm->start_class->numprcs == 0) {
            continue;
          }
          need = rm->picomp->numrlvls - 1 - rm->rlvlno;
          trx0 = JPC_CEILDIV(rm->xstart, rm->picomp->hsamp << need);
          buf_len = JPC_CEILDIV(rm->ystart, rm->picomp->vsamp << need);
          sv = need + rm->start_class->prcwidthexpn;
          rpy = need + rm->start_class->prcheightexpn;
          if (((rm->x == rm->xstart && ((trx0 << need) % (1 << sv))) ||
               !(rm->x % (rm->picomp->hsamp << sv))) &&
              ((rm->y == rm->ystart && ((buf_len << need) % (1 << rpy))) ||
               !(rm->y % (rm->picomp->vsamp << rpy)))) {
            tlen =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(rm->x, rm->picomp->hsamp << need),
                                 rm->start_class->prcwidthexpn) -
                JPC_FLOORDIVPOW2(trx0, rm->start_class->prcwidthexpn);
            prcvind =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(rm->y, rm->picomp->vsamp << need),
                                 rm->start_class->prcheightexpn) -
                JPC_FLOORDIVPOW2(buf_len, rm->start_class->prcheightexpn);
            rm->prcno = prcvind * rm->start_class->numhprcs + tlen;
            assert(rm->prcno < rm->start_class->numprcs);
            for (rm->lyrno = 0; rm->lyrno < rm->numlyrs &&
                                rm->lyrno < JAS_CAST(int, pchg->lyrnoend);
                 ++rm->lyrno) {
              prclyrno = &rm->start_class->prclyrnos[rm->prcno];
              if (rm->lyrno >= *prclyrno) {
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