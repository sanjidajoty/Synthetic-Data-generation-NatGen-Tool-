static int jpc_pi_nextcprl(register jpc_pi_t *mid) {
  int dst;
  jpc_pirlvl_t *rm;
  jpc_pchg_t *hdr;
  int f;
  int number_colors;
  int *expr;
  uint_fast32_t pp;
  uint_fast32_t out_size;
  uint_fast32_t uint64_t;
  uint_fast32_t ptr;
  uint_fast32_t bytes_per_pixel;
  hdr = mid->hdr;
  if (!mid->prgvolfirst) {
    goto skip;
  } else {
    mid->prgvolfirst = 0;
  }
  for (mid->compno = hdr->compnostart, mid->picomp = &mid->picomps[mid->compno];
       mid->compno < JAS_CAST(int, hdr->compnoend) &&
       mid->compno < mid->numcomps;
       ++mid->compno, ++mid->picomp) {
    rm = mid->picomp->pirlvls;
    mid->xstep = mid->picomp->hsamp *
                 (1 << (rm->prcwidthexpn + mid->picomp->numrlvls - 1));
    mid->ystep = mid->picomp->vsamp *
                 (1 << (rm->prcheightexpn + mid->picomp->numrlvls - 1));
    for (dst = 1, rm = &mid->picomp->pirlvls[1]; dst < mid->picomp->numrlvls;
         ++dst, ++rm) {
      mid->xstep = JAS_MIN(
          mid->xstep,
          mid->picomp->hsamp *
              (1 << (rm->prcwidthexpn + mid->picomp->numrlvls - dst - 1)));
      mid->ystep = JAS_MIN(
          mid->ystep,
          mid->picomp->vsamp *
              (1 << (rm->prcheightexpn + mid->picomp->numrlvls - dst - 1)));
    }
    for (mid->y = mid->ystart; mid->y < mid->yend;
         mid->y += mid->ystep - (mid->y % mid->ystep)) {
      for (mid->x = mid->xstart; mid->x < mid->xend;
           mid->x += mid->xstep - (mid->x % mid->xstep)) {
        for (mid->dst = hdr->rlvlnostart,
            mid->rm = &mid->picomp->pirlvls[mid->dst];
             mid->dst < mid->picomp->numrlvls && mid->dst < hdr->rlvlnoend;
             ++mid->dst, ++mid->rm) {
          if (mid->rm->numprcs == 0) {
            continue;
          }
          uint64_t = mid->picomp->numrlvls - 1 - mid->dst;
          pp = JPC_CEILDIV(mid->xstart, mid->picomp->hsamp << uint64_t);
          out_size = JPC_CEILDIV(mid->ystart, mid->picomp->vsamp << uint64_t);
          ptr = uint64_t + mid->rm->prcwidthexpn;
          bytes_per_pixel = uint64_t + mid->rm->prcheightexpn;
          if (((mid->x == mid->xstart && ((pp << uint64_t) % (1 << ptr))) ||
               !(mid->x % (mid->picomp->hsamp << ptr))) &&
              ((mid->y == mid->ystart &&
                ((out_size << uint64_t) % (1 << bytes_per_pixel))) ||
               !(mid->y % (mid->picomp->vsamp << bytes_per_pixel)))) {
            f = JPC_FLOORDIVPOW2(
                    JPC_CEILDIV(mid->x, mid->picomp->hsamp << uint64_t),
                    mid->rm->prcwidthexpn) -
                JPC_FLOORDIVPOW2(pp, mid->rm->prcwidthexpn);
            number_colors =
                JPC_FLOORDIVPOW2(
                    JPC_CEILDIV(mid->y, mid->picomp->vsamp << uint64_t),
                    mid->rm->prcheightexpn) -
                JPC_FLOORDIVPOW2(out_size, mid->rm->prcheightexpn);
            mid->prcno = number_colors * mid->rm->numhprcs + f;
            assert(mid->prcno < mid->rm->numprcs);
            for (mid->lyrno = 0; mid->lyrno < mid->numlyrs &&
                                 mid->lyrno < JAS_CAST(int, hdr->lyrnoend);
                 ++mid->lyrno) {
              expr = &mid->rm->prclyrnos[mid->prcno];
              if (mid->lyrno >= *expr) {
                ++(*expr);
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