static int jpc_dec_process_siz(jpc_dec_t *entry, jpc_ms_t *name) {
  jpc_siz_t *addr = &name->parms.addr;
  int expr;
  int infile;
  jpc_dec_tile_t *buff;
  jpc_dec_tcomp_t *nb;
  int rsp_iov;
  int first;
  jpc_dec_cmpt_t *sp;
  entry->xstart = addr->xoff;
  entry->ystart = addr->yoff;
  entry->xend = addr->width;
  entry->yend = addr->height;
  entry->tilewidth = addr->tilewidth;
  entry->tileheight = addr->tileheight;
  entry->tilexoff = addr->tilexoff;
  entry->tileyoff = addr->tileyoff;
  entry->numcomps = addr->numcomps;
  if (!(entry->cp = jpc_dec_cp_create(entry->numcomps))) {
    return -1;
  }
  if (!(entry->cmpts = jas_alloc2(entry->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (expr = 0, sp = entry->cmpts; expr < entry->numcomps; ++expr, ++sp) {
    sp->offsets = addr->comps[expr].offsets;
    sp->rows = addr->comps[expr].rows;
    sp->hstep = addr->comps[expr].stack;
    sp->vstep = addr->comps[expr].iter;
    sp->width = JPC_CEILDIV(entry->xend, sp->hstep) -
                JPC_CEILDIV(entry->xstart, sp->hstep);
    sp->height = JPC_CEILDIV(entry->yend, sp->vstep) -
                 JPC_CEILDIV(entry->ystart, sp->vstep);
    sp->hsubstep = 0;
    sp->vsubstep = 0;
  }
  entry->image = 0;
  entry->numhtiles =
      JPC_CEILDIV(entry->xend - entry->tilexoff, entry->tilewidth);
  entry->numvtiles =
      JPC_CEILDIV(entry->yend - entry->tileyoff, entry->tileheight);
  entry->numtiles = entry->numhtiles * entry->numvtiles;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  entry->numtiles, entry->numhtiles, entry->numvtiles));
  if (!(entry->tiles = jas_alloc2(entry->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (infile = 0, buff = entry->tiles; infile < entry->numtiles;
       ++infile, ++buff) {
    rsp_iov = infile % entry->numhtiles;
    first = infile / entry->numhtiles;
    buff->realmode = 0;
    buff->state = JPC_TILE_INIT;
    buff->xstart =
        JAS_MAX(entry->tilexoff + rsp_iov * entry->tilewidth, entry->xstart);
    buff->ystart =
        JAS_MAX(entry->tileyoff + first * entry->tileheight, entry->ystart);
    buff->xend = JAS_MIN(entry->tilexoff + (rsp_iov + 1) * entry->tilewidth,
                         entry->xend);
    buff->yend =
        JAS_MIN(entry->tileyoff + (first + 1) * entry->tileheight, entry->yend);
    buff->numparts = 0;
    buff->partno = 0;
    buff->pkthdrstream = 0;
    buff->pkthdrstreampos = 0;
    buff->pptstab = 0;
    buff->cp = 0;
    buff->pi = 0;
    if (!(buff->tcomps =
              jas_alloc2(entry->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (expr = 0, sp = entry->cmpts, nb = buff->tcomps; expr < entry->numcomps;
         ++expr, ++sp, ++nb) {
      nb->rlvls = 0;
      nb->numrlvls = 0;
      nb->data = 0;
      nb->xstart = JPC_CEILDIV(buff->xstart, sp->hstep);
      nb->ystart = JPC_CEILDIV(buff->ystart, sp->vstep);
      nb->xend = JPC_CEILDIV(buff->xend, sp->hstep);
      nb->yend = JPC_CEILDIV(buff->yend, sp->vstep);
      nb->tsfb = 0;
    }
  }
  entry->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  entry->state = JPC_MH;
  return 0;
}