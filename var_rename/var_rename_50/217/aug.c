static int jpc_dec_process_siz(jpc_dec_t *dec, jpc_ms_t *prec) {
  jpc_siz_t *sdb = &prec->parms.sdb;
  int compno;
  int tileno;
  jpc_dec_tile_t *uid;
  jpc_dec_tcomp_t *tcomp;
  int j;
  int vtileno;
  jpc_dec_cmpt_t *cmpt;
  dec->xstart = sdb->xoff;
  dec->ystart = sdb->yoff;
  dec->xend = sdb->width;
  dec->yend = sdb->height;
  dec->tilewidth = sdb->tilewidth;
  dec->tileheight = sdb->tileheight;
  dec->tilexoff = sdb->tilexoff;
  dec->tileyoff = sdb->tileyoff;
  dec->numcomps = sdb->numcomps;
  if (!(dec->cp = jpc_dec_cp_create(dec->numcomps))) {
    return -1;
  }
  if (!(dec->cmpts = jas_alloc2(dec->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (compno = 0, cmpt = dec->cmpts; compno < dec->numcomps;
       ++compno, ++cmpt) {
    cmpt->compno = sdb->comps[compno].compno;
    cmpt->request = sdb->comps[compno].request;
    cmpt->hstep = sdb->comps[compno].maxcount;
    cmpt->vstep = sdb->comps[compno].vsamp;
    cmpt->width = JPC_CEILDIV(dec->xend, cmpt->hstep) -
                  JPC_CEILDIV(dec->xstart, cmpt->hstep);
    cmpt->height = JPC_CEILDIV(dec->yend, cmpt->vstep) -
                   JPC_CEILDIV(dec->ystart, cmpt->vstep);
    cmpt->hsubstep = 0;
    cmpt->vsubstep = 0;
  }
  dec->image = 0;
  dec->numhtiles = JPC_CEILDIV(dec->xend - dec->tilexoff, dec->tilewidth);
  dec->numvtiles = JPC_CEILDIV(dec->yend - dec->tileyoff, dec->tileheight);
  dec->numtiles = dec->numhtiles * dec->numvtiles;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  dec->numtiles, dec->numhtiles, dec->numvtiles));
  if (!(dec->tiles = jas_alloc2(dec->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (tileno = 0, uid = dec->tiles; tileno < dec->numtiles; ++tileno, ++uid) {
    j = tileno % dec->numhtiles;
    vtileno = tileno / dec->numhtiles;
    uid->realmode = 0;
    uid->state = JPC_TILE_INIT;
    uid->xstart = JAS_MAX(dec->tilexoff + j * dec->tilewidth, dec->xstart);
    uid->ystart =
        JAS_MAX(dec->tileyoff + vtileno * dec->tileheight, dec->ystart);
    uid->xend = JAS_MIN(dec->tilexoff + (j + 1) * dec->tilewidth, dec->xend);
    uid->yend =
        JAS_MIN(dec->tileyoff + (vtileno + 1) * dec->tileheight, dec->yend);
    uid->numparts = 0;
    uid->partno = 0;
    uid->pkthdrstream = 0;
    uid->pkthdrstreampos = 0;
    uid->pptstab = 0;
    uid->cp = 0;
    uid->pi = 0;
    if (!(uid->tcomps = jas_alloc2(dec->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (compno = 0, cmpt = dec->cmpts, tcomp = uid->tcomps;
         compno < dec->numcomps; ++compno, ++cmpt, ++tcomp) {
      tcomp->rlvls = 0;
      tcomp->numrlvls = 0;
      tcomp->data = 0;
      tcomp->xstart = JPC_CEILDIV(uid->xstart, cmpt->hstep);
      tcomp->ystart = JPC_CEILDIV(uid->ystart, cmpt->vstep);
      tcomp->xend = JPC_CEILDIV(uid->xend, cmpt->hstep);
      tcomp->yend = JPC_CEILDIV(uid->yend, cmpt->vstep);
      tcomp->tsfb = 0;
    }
  }
  dec->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  dec->state = JPC_MH;
  return 0;
}