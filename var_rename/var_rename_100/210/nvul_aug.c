static int jpc_pi_nextcprl(register jpc_pi_t *sg) {
  int section;
  jpc_pirlvl_t *mid;
  jpc_pchg_t *id;
  int l;
  int p_image;
  int *r;
  uint_fast32_t sz;
  uint_fast32_t planes;
  uint_fast32_t proto;
  uint_fast32_t unknown5;
  uint_fast32_t max;
  id = sg->id;
  if (!sg->prgvolfirst) {
    goto skip;
  } else {
    sg->prgvolfirst = 0;
  }
  for (sg->compno = id->compnostart, sg->picomp = &sg->picomps[sg->compno];
       sg->compno < JAS_CAST(int, id->compnoend) && sg->compno < sg->numcomps;
       ++sg->compno, ++sg->picomp) {
    mid = sg->picomp->pirlvls;
    sg->xstep =
        sg->picomp->hsamp * (JAS_CAST(uint_fast32_t, 1)
                             << (mid->prcwidthexpn + sg->picomp->numrlvls - 1));
    sg->ystep = sg->picomp->vsamp *
                (JAS_CAST(uint_fast32_t, 1)
                 << (mid->prcheightexpn + sg->picomp->numrlvls - 1));
    for (section = 1, mid = &sg->picomp->pirlvls[1];
         section < sg->picomp->numrlvls; ++section, ++mid) {
      sg->xstep = JAS_MIN(
          sg->xstep,
          sg->picomp->hsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (mid->prcwidthexpn + sg->picomp->numrlvls - section - 1)));
      sg->ystep = JAS_MIN(
          sg->ystep,
          sg->picomp->vsamp *
              (JAS_CAST(uint_fast32_t, 1)
               << (mid->prcheightexpn + sg->picomp->numrlvls - section - 1)));
    }
    for (sg->y = sg->ystart; sg->y < sg->yend;
         sg->y += sg->ystep - (sg->y % sg->ystep)) {
      for (sg->x = sg->xstart; sg->x < sg->xend;
           sg->x += sg->xstep - (sg->x % sg->xstep)) {
        for (sg->section = id->rlvlnostart,
            sg->mid = &sg->picomp->pirlvls[sg->section];
             sg->section < sg->picomp->numrlvls && sg->section < id->rlvlnoend;
             ++sg->section, ++sg->mid) {
          if (sg->mid->numprcs == 0) {
            continue;
          }
          proto = sg->picomp->numrlvls - 1 - sg->section;
          sz = JPC_CEILDIV(sg->xstart, sg->picomp->hsamp << proto);
          planes = JPC_CEILDIV(sg->ystart, sg->picomp->vsamp << proto);
          unknown5 = proto + sg->mid->prcwidthexpn;
          max = proto + sg->mid->prcheightexpn;
          if (((sg->x == sg->xstart && ((sz << proto) % (1 << unknown5))) ||
               !(sg->x % (sg->picomp->hsamp << unknown5))) &&
              ((sg->y == sg->ystart && ((planes << proto) % (1 << max))) ||
               !(sg->y % (sg->picomp->vsamp << max)))) {
            l = JPC_FLOORDIVPOW2(JPC_CEILDIV(sg->x, sg->picomp->hsamp << proto),
                                 sg->mid->prcwidthexpn) -
                JPC_FLOORDIVPOW2(sz, sg->mid->prcwidthexpn);
            p_image =
                JPC_FLOORDIVPOW2(JPC_CEILDIV(sg->y, sg->picomp->vsamp << proto),
                                 sg->mid->prcheightexpn) -
                JPC_FLOORDIVPOW2(planes, sg->mid->prcheightexpn);
            sg->prcno = p_image * sg->mid->numhprcs + l;
            assert(sg->prcno < sg->mid->numprcs);
            for (sg->lyrno = 0; sg->lyrno < sg->numlyrs &&
                                sg->lyrno < JAS_CAST(int, id->lyrnoend);
                 ++sg->lyrno) {
              r = &sg->mid->prclyrnos[sg->prcno];
              if (sg->lyrno >= *r) {
                ++(*r);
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