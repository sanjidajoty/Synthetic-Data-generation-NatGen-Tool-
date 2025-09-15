static int jpc_dec_process_siz(jpc_dec_t *dec, jpc_ms_t *prev) {
  jpc_siz_t *siz = &prev->parms.siz;
  int compno;
  int buf;
  jpc_dec_tile_t *dst;
  jpc_dec_tcomp_t *tcomp;
  int z2;
  int size_offset;
  jpc_dec_cmpt_t *cmpt;
  size_t src_size;
  dec->xstart = siz->xoff;
  dec->ystart = siz->yoff;
  dec->xend = siz->width;
  dec->yend = siz->height;
  dec->tilewidth = siz->tilewidth;
  dec->tileheight = siz->tileheight;
  dec->tilexoff = siz->tilexoff;
  dec->tileyoff = siz->tileyoff;
  dec->numcomps = siz->numcomps;
  if (!(dec->cp = jpc_dec_cp_create(dec->numcomps))) {
    return -1;
  }
  if (!(dec->cmpts = jas_alloc2(dec->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (compno = 0, cmpt = dec->cmpts; compno < dec->numcomps;
       ++compno, ++cmpt) {
    cmpt->prec = siz->comps[compno].prec;
    cmpt->sgnd = siz->comps[compno].sgnd;
    cmpt->hstep = siz->comps[compno].uid;
    cmpt->vstep = siz->comps[compno].count;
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
  if (!jas_safe_size_mul(dec->numhtiles, dec->numvtiles, &src_size)) {
    return -1;
  }
  dec->numtiles = src_size;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  dec->numtiles, dec->numhtiles, dec->numvtiles));
  if (!(dec->tiles = jas_alloc2(dec->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (buf = 0, dst = dec->tiles; buf < dec->numtiles; ++buf, ++dst) {
    z2 = buf % dec->numhtiles;
    size_offset = buf / dec->numhtiles;
    dst->realmode = 0;
    dst->state = JPC_TILE_INIT;
    dst->xstart = JAS_MAX(dec->tilexoff + z2 * dec->tilewidth, dec->xstart);
    dst->ystart =
        JAS_MAX(dec->tileyoff + size_offset * dec->tileheight, dec->ystart);
    dst->xend = JAS_MIN(dec->tilexoff + (z2 + 1) * dec->tilewidth, dec->xend);
    dst->yend =
        JAS_MIN(dec->tileyoff + (size_offset + 1) * dec->tileheight, dec->yend);
    dst->numparts = 0;
    dst->partno = 0;
    dst->pkthdrstream = 0;
    dst->pkthdrstreampos = 0;
    dst->pptstab = 0;
    dst->cp = 0;
    dst->pi = 0;
    if (!(dst->tcomps = jas_alloc2(dec->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (compno = 0, cmpt = dec->cmpts, tcomp = dst->tcomps;
         compno < dec->numcomps; ++compno, ++cmpt, ++tcomp) {
      tcomp->rlvls = 0;
      tcomp->numrlvls = 0;
      tcomp->data = 0;
      tcomp->xstart = JPC_CEILDIV(dst->xstart, cmpt->hstep);
      tcomp->ystart = JPC_CEILDIV(dst->ystart, cmpt->vstep);
      tcomp->xend = JPC_CEILDIV(dst->xend, cmpt->hstep);
      tcomp->yend = JPC_CEILDIV(dst->yend, cmpt->vstep);
      tcomp->tsfb = 0;
    }
  }
  dec->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  dec->state = JPC_MH;
  return 0;
}