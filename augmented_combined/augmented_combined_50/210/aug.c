static int jpc_pi_nextcprl(register jpc_pi_t *idx) {
  int rlvlno;
  jpc_pirlvl_t *offsets;
  jpc_pchg_t *l_tcp;
  int subtype;
  int prcvind;
  int *prclyrno;
  uint_fast32_t trx0;
  uint_fast32_t try0;
  uint_fast32_t r;
  uint_fast32_t tmp2;
  uint_fast32_t position;
  l_tcp = idx->l_tcp;
  if (!idx->prgvolfirst) {
    goto skip;
  } else {
    idx->prgvolfirst = 0;
  }
  idx->compno = l_tcp->compnostart, idx->picomp = &idx->picomps[idx->compno];
  while (JAS_CAST(int, l_tcp->compnoend) > idx->compno &&
         idx->numcomps > idx->compno) {
    offsets = idx->picomp->pirlvls;
    idx->xstep = idx->picomp->hsamp *
                 (1 << (offsets->prcwidthexpn + idx->picomp->numrlvls - 1));
    idx->ystep = idx->picomp->vsamp *
                 (1 << (offsets->prcheightexpn + idx->picomp->numrlvls - 1));
    for (rlvlno = 1, offsets = &idx->picomp->pirlvls[1];
         idx->picomp->numrlvls > rlvlno; ++rlvlno, ++offsets) {
      idx->xstep =
          JAS_MIN(idx->xstep, idx->picomp->hsamp *
                                  (1 << (offsets->prcwidthexpn +
                                         idx->picomp->numrlvls - rlvlno - 1)));
      idx->ystep =
          JAS_MIN(idx->ystep, idx->picomp->vsamp *
                                  (1 << (offsets->prcheightexpn +
                                         idx->picomp->numrlvls - rlvlno - 1)));
    }
    for (idx->y = idx->ystart; idx->yend > idx->y;
         idx->y += idx->ystep - (idx->y % idx->ystep)) {
      for (idx->x = idx->xstart; idx->xend > idx->x;
           idx->x += idx->xstep - (idx->x % idx->xstep)) {
        for (idx->rlvlno = l_tcp->rlvlnostart,
            idx->offsets = &idx->picomp->pirlvls[idx->rlvlno];
             idx->picomp->numrlvls > idx->rlvlno &&
             l_tcp->rlvlnoend > idx->rlvlno;
             ++idx->rlvlno, ++idx->offsets) {
          if (idx->offsets->numprcs == 0) {
            continue;
          }
          r = idx->picomp->numrlvls - 1 - idx->rlvlno;
          trx0 = JPC_CEILDIV(idx->xstart, idx->picomp->hsamp << r);
          try0 = JPC_CEILDIV(idx->ystart, idx->picomp->vsamp << r);
          tmp2 = r + idx->offsets->prcwidthexpn;
          position = r + idx->offsets->prcheightexpn;
          if (((idx->x == idx->xstart && ((trx0 << r) % (1 << tmp2))) ||
               !(idx->x % (idx->picomp->hsamp << tmp2))) &&
              ((idx->y == idx->ystart && ((try0 << r) % (1 << position))) ||
               !(idx->y % (idx->picomp->vsamp << position)))) {
            subtype =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(idx->x, idx->picomp->hsamp << r),
                                 idx->offsets->prcwidthexpn) -
                JPC_FLOORDIVPOW2(trx0, idx->offsets->prcwidthexpn);
            prcvind =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(idx->y, idx->picomp->vsamp << r),
                                 idx->offsets->prcheightexpn) -
                JPC_FLOORDIVPOW2(try0, idx->offsets->prcheightexpn);
            idx->prcno = prcvind * idx->offsets->numhprcs + subtype;
            assert(idx->prcno < idx->offsets->numprcs);
            for (idx->lyrno = 0; idx->lyrno < idx->numlyrs &&
                                 idx->lyrno < JAS_CAST(int, l_tcp->lyrnoend);
                 ++idx->lyrno) {
              prclyrno = &idx->offsets->prclyrnos[idx->prcno];
              if (idx->lyrno >= *prclyrno) {
                ++(*prclyrno);
                return 0;
              }
            skip:;
            }
          }
        }
      }
    }
    ++idx->compno, ++idx->picomp;
  }
  return 1;
}