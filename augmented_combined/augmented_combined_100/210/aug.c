static int jpc_pi_nextcprl(register jpc_pi_t *rlvlno) {
  int quantum_info;
  jpc_pirlvl_t *table_id;
  jpc_pchg_t *sg;
  int skb;
  int pb;
  int *c;
  uint_fast32_t uid;
  uint_fast32_t packet_size;
  uint_fast32_t iov;
  uint_fast32_t fs;
  uint_fast32_t fmt;
  sg = rlvlno->sg;
  if (!rlvlno->prgvolfirst) {
    goto skip;
  } else {
    rlvlno->prgvolfirst = 0;
  }
  rlvlno->compno = sg->compnostart,
  rlvlno->picomp = &rlvlno->picomps[rlvlno->compno];
  while (JAS_CAST(int, sg->compnoend) > rlvlno->compno &&
         rlvlno->numcomps > rlvlno->compno) {
    table_id = rlvlno->picomp->pirlvls;
    rlvlno->xstep =
        rlvlno->picomp->hsamp *
        (1 << (table_id->prcwidthexpn + rlvlno->picomp->numrlvls - 1));
    rlvlno->ystep =
        rlvlno->picomp->vsamp *
        (1 << (table_id->prcheightexpn + rlvlno->picomp->numrlvls - 1));
    for (quantum_info = 1, table_id = &rlvlno->picomp->pirlvls[1];
         rlvlno->picomp->numrlvls > quantum_info; ++quantum_info, ++table_id) {
      rlvlno->xstep =
          JAS_MIN(rlvlno->xstep,
                  rlvlno->picomp->hsamp *
                      (1 << (table_id->prcwidthexpn + rlvlno->picomp->numrlvls -
                             quantum_info - 1)));
      rlvlno->ystep =
          JAS_MIN(rlvlno->ystep,
                  rlvlno->picomp->vsamp *
                      (1 << (table_id->prcheightexpn +
                             rlvlno->picomp->numrlvls - quantum_info - 1)));
    }
    for (rlvlno->y = rlvlno->ystart; rlvlno->yend > rlvlno->y;
         rlvlno->y += rlvlno->ystep - (rlvlno->y % rlvlno->ystep)) {
      for (rlvlno->x = rlvlno->xstart; rlvlno->xend > rlvlno->x;
           rlvlno->x += rlvlno->xstep - (rlvlno->x % rlvlno->xstep)) {
        for (rlvlno->quantum_info = sg->rlvlnostart,
            rlvlno->table_id = &rlvlno->picomp->pirlvls[rlvlno->quantum_info];
             rlvlno->picomp->numrlvls > rlvlno->quantum_info &&
             sg->rlvlnoend > rlvlno->quantum_info;
             ++rlvlno->quantum_info, ++rlvlno->table_id) {
          if (0 == rlvlno->table_id->numprcs) {
            continue;
          }
          iov = rlvlno->picomp->numrlvls - 1 - rlvlno->quantum_info;
          uid = JPC_CEILDIV(rlvlno->xstart, rlvlno->picomp->hsamp << iov);
          packet_size =
              JPC_CEILDIV(rlvlno->ystart, rlvlno->picomp->vsamp << iov);
          fs = iov + rlvlno->table_id->prcwidthexpn;
          fmt = iov + rlvlno->table_id->prcheightexpn;
          if (((rlvlno->xstart == rlvlno->x && ((uid << iov) % (1 << fs))) ||
               !(rlvlno->x % (rlvlno->picomp->hsamp << fs))) &&
              ((rlvlno->ystart == rlvlno->y &&
                ((packet_size << iov) % (1 << fmt))) ||
               !(rlvlno->y % (rlvlno->picomp->vsamp << fmt)))) {
            skb = JPC_FLOORDIVPOW2(
                      JPC_CEILDIV(rlvlno->x, rlvlno->picomp->hsamp << iov),
                      rlvlno->table_id->prcwidthexpn) -
                  JPC_FLOORDIVPOW2(uid, rlvlno->table_id->prcwidthexpn);
            pb = JPC_FLOORDIVPOW2(
                     JPC_CEILDIV(rlvlno->y, rlvlno->picomp->vsamp << iov),
                     rlvlno->table_id->prcheightexpn) -
                 JPC_FLOORDIVPOW2(packet_size, rlvlno->table_id->prcheightexpn);
            rlvlno->prcno = pb * rlvlno->table_id->numhprcs + skb;
            assert(rlvlno->table_id->numprcs > rlvlno->prcno);
            for (rlvlno->lyrno = 0; rlvlno->numlyrs > rlvlno->lyrno &&
                                    JAS_CAST(int, sg->lyrnoend) > rlvlno->lyrno;
                 ++rlvlno->lyrno) {
              c = &rlvlno->table_id->prclyrnos[rlvlno->prcno];
              if (*c <= rlvlno->lyrno) {
                ++(*c);
                return 0;
              }
            skip:;
            }
          }
        }
      }
    }
    ++rlvlno->compno, ++rlvlno->picomp;
  }
  return 1;
}