static int jpc_dec_process_siz(jpc_dec_t *block, jpc_ms_t *ms) {
  jpc_siz_t *siz = &ms->parms.siz;
  int tmp;
  int tileno;
  jpc_dec_tile_t *tile;
  jpc_dec_tcomp_t *result;
  int htileno;
  int tile_width;
  jpc_dec_cmpt_t *state;
  size_t size;
  block->xstart = siz->xoff;
  block->ystart = siz->yoff;
  block->xend = siz->width;
  block->yend = siz->height;
  block->tilewidth = siz->tilewidth;
  block->tileheight = siz->tileheight;
  block->tilexoff = siz->tilexoff;
  block->tileyoff = siz->tileyoff;
  block->numcomps = siz->numcomps;
  if (!(block->cp = jpc_dec_cp_create(block->numcomps))) {
    return -1;
  }
  if (!(block->cmpts = jas_alloc2(block->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (tmp = 0, state = block->cmpts; block->numcomps > tmp; ++tmp, ++state) {
    state->req = siz->comps[tmp].req;
    state->name = siz->comps[tmp].name;
    state->hstep = siz->comps[tmp].first;
    state->vstep = siz->comps[tmp].vsamp;
    state->width = JPC_CEILDIV(block->xend, state->hstep) -
                   JPC_CEILDIV(block->xstart, state->hstep);
    state->height = JPC_CEILDIV(block->yend, state->vstep) -
                    JPC_CEILDIV(block->ystart, state->vstep);
    state->hsubstep = 0;
    state->vsubstep = 0;
  }
  block->image = 0;
  block->numhtiles =
      JPC_CEILDIV(block->xend - block->tilexoff, block->tilewidth);
  block->numvtiles =
      JPC_CEILDIV(block->yend - block->tileyoff, block->tileheight);
  if (!jas_safe_size_mul(block->numhtiles, block->numvtiles, &size)) {
    return -1;
  }
  block->numtiles = size;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  block->numtiles, block->numhtiles, block->numvtiles));
  if (!(block->tiles = jas_alloc2(block->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  tileno = 0, tile = block->tiles;
  while (block->numtiles > tileno) {
    htileno = tileno % block->numhtiles;
    tile_width = tileno / block->numhtiles;
    tile->realmode = 0;
    tile->state = JPC_TILE_INIT;
    tile->xstart =
        JAS_MAX(block->tilexoff + htileno * block->tilewidth, block->xstart);
    tile->ystart = JAS_MAX(block->tileyoff + tile_width * block->tileheight,
                           block->ystart);
    tile->xend = JAS_MIN(block->tilexoff + (htileno + 1) * block->tilewidth,
                         block->xend);
    tile->yend = JAS_MIN(block->tileyoff + (tile_width + 1) * block->tileheight,
                         block->yend);
    tile->numparts = 0;
    tile->partno = 0;
    tile->pkthdrstream = 0;
    tile->pkthdrstreampos = 0;
    tile->pptstab = 0;
    tile->cp = 0;
    tile->pi = 0;
    if (!(tile->tcomps =
              jas_alloc2(block->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (tmp = 0, state = block->cmpts, result = tile->tcomps;
         tmp < block->numcomps; ++tmp, ++state, ++result) {
      result->rlvls = 0;
      result->numrlvls = 0;
      result->data = 0;
      result->xstart = JPC_CEILDIV(tile->xstart, state->hstep);
      result->ystart = JPC_CEILDIV(tile->ystart, state->vstep);
      result->xend = JPC_CEILDIV(tile->xend, state->hstep);
      result->yend = JPC_CEILDIV(tile->yend, state->vstep);
      result->tsfb = 0;
    }
    ++tileno, ++tile;
  }
  block->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  block->state = JPC_MH;
  return 0;
}