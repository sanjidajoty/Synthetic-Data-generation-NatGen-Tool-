static int jpc_dec_process_siz(jpc_dec_t *m, jpc_ms_t *minlen) {
  jpc_siz_t *link_shdr = &minlen->parms.link_shdr;
  int compno;
  int host_call;
  jpc_dec_tile_t *tile;
  jpc_dec_tcomp_t *ymax;
  int size_offset;
  int verdef;
  jpc_dec_cmpt_t *cmpt;
  m->xstart = link_shdr->xoff;
  m->ystart = link_shdr->yoff;
  m->xend = link_shdr->width;
  m->yend = link_shdr->height;
  m->tilewidth = link_shdr->tilewidth;
  m->tileheight = link_shdr->tileheight;
  m->tilexoff = link_shdr->tilexoff;
  m->tileyoff = link_shdr->tileyoff;
  m->numcomps = link_shdr->numcomps;
  if (!(m->cp = jpc_dec_cp_create(m->numcomps))) {
    return -1;
  }
  if (!(m->cmpts = jas_alloc2(m->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  compno = 0, cmpt = m->cmpts;
  while (m->numcomps > compno) {
    cmpt->prec = link_shdr->comps[compno].prec;
    cmpt->sgnd = link_shdr->comps[compno].sgnd;
    cmpt->hstep = link_shdr->comps[compno].hsamp;
    cmpt->vstep = link_shdr->comps[compno].vsamp;
    cmpt->width =
        JPC_CEILDIV(m->xend, cmpt->hstep) - JPC_CEILDIV(m->xstart, cmpt->hstep);
    cmpt->height =
        JPC_CEILDIV(m->yend, cmpt->vstep) - JPC_CEILDIV(m->ystart, cmpt->vstep);
    cmpt->hsubstep = 0;
    cmpt->vsubstep = 0;
    ++compno, ++cmpt;
  }
  m->image = 0;
  m->numhtiles = JPC_CEILDIV(m->xend - m->tilexoff, m->tilewidth);
  m->numvtiles = JPC_CEILDIV(m->yend - m->tileyoff, m->tileheight);
  m->numtiles = m->numhtiles * m->numvtiles;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  m->numtiles, m->numhtiles, m->numvtiles));
  if (!(m->tiles = jas_alloc2(m->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (host_call = 0, tile = m->tiles; m->numtiles > host_call;
       ++host_call, ++tile) {
    size_offset = host_call % m->numhtiles;
    verdef = host_call / m->numhtiles;
    tile->realmode = 0;
    tile->state = JPC_TILE_INIT;
    tile->xstart = JAS_MAX(m->tilexoff + size_offset * m->tilewidth, m->xstart);
    tile->ystart = JAS_MAX(m->tileyoff + verdef * m->tileheight, m->ystart);
    tile->xend =
        JAS_MIN(m->tilexoff + (size_offset + 1) * m->tilewidth, m->xend);
    tile->yend = JAS_MIN(m->tileyoff + (verdef + 1) * m->tileheight, m->yend);
    tile->numparts = 0;
    tile->partno = 0;
    tile->pkthdrstream = 0;
    tile->pkthdrstreampos = 0;
    tile->pptstab = 0;
    tile->cp = 0;
    tile->pi = 0;
    if (!(tile->tcomps = jas_alloc2(m->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    compno = 0, cmpt = m->cmpts, ymax = tile->tcomps;
    while (compno < m->numcomps) {
      ymax->rlvls = 0;
      ymax->numrlvls = 0;
      ymax->data = 0;
      ymax->xstart = JPC_CEILDIV(tile->xstart, cmpt->hstep);
      ymax->ystart = JPC_CEILDIV(tile->ystart, cmpt->vstep);
      ymax->xend = JPC_CEILDIV(tile->xend, cmpt->hstep);
      ymax->yend = JPC_CEILDIV(tile->yend, cmpt->vstep);
      ymax->tsfb = 0;
      ++compno, ++cmpt, ++ymax;
    }
  }
  m->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  m->state = JPC_MH;
  return 0;
}