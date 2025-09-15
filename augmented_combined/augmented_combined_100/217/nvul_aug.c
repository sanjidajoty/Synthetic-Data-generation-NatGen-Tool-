static int jpc_dec_process_siz(jpc_dec_t *types_size, jpc_ms_t *logging) {
  jpc_siz_t *read_property = &logging->parms.read_property;
  int src_size;
  int palette;
  jpc_dec_tile_t *module;
  jpc_dec_tcomp_t *signature;
  int samples_per_pixel;
  int number_pixels;
  jpc_dec_cmpt_t *sbuf;
  size_t std;
  types_size->xstart = read_property->xoff;
  types_size->ystart = read_property->yoff;
  types_size->xend = read_property->width;
  types_size->yend = read_property->height;
  types_size->tilewidth = read_property->tilewidth;
  types_size->tileheight = read_property->tileheight;
  types_size->tilexoff = read_property->tilexoff;
  types_size->tileyoff = read_property->tileyoff;
  types_size->numcomps = read_property->numcomps;
  if (!(types_size->cp = jpc_dec_cp_create(types_size->numcomps))) {
    return -1;
  }
  if (!(types_size->cmpts =
            jas_alloc2(types_size->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (src_size = 0, sbuf = types_size->cmpts; types_size->numcomps > src_size;
       ++src_size, ++sbuf) {
    sbuf->end = read_property->comps[src_size].end;
    sbuf->one = read_property->comps[src_size].one;
    sbuf->hstep = read_property->comps[src_size].subtype;
    sbuf->vstep = read_property->comps[src_size].parent;
    sbuf->width = JPC_CEILDIV(types_size->xend, sbuf->hstep) -
                  JPC_CEILDIV(types_size->xstart, sbuf->hstep);
    sbuf->height = JPC_CEILDIV(types_size->yend, sbuf->vstep) -
                   JPC_CEILDIV(types_size->ystart, sbuf->vstep);
    sbuf->hsubstep = 0;
    sbuf->vsubstep = 0;
  }
  types_size->image = 0;
  types_size->numhtiles = JPC_CEILDIV(types_size->xend - types_size->tilexoff,
                                      types_size->tilewidth);
  types_size->numvtiles = JPC_CEILDIV(types_size->yend - types_size->tileyoff,
                                      types_size->tileheight);
  if (!jas_safe_size_mul(types_size->numhtiles, types_size->numvtiles, &std)) {
    return -1;
  }
  types_size->numtiles = std;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  types_size->numtiles, types_size->numhtiles,
                  types_size->numvtiles));
  if (!(types_size->tiles =
            jas_alloc2(types_size->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  palette = 0, module = types_size->tiles;
  while (types_size->numtiles > palette) {
    samples_per_pixel = palette % types_size->numhtiles;
    number_pixels = palette / types_size->numhtiles;
    module->realmode = 0;
    module->state = JPC_TILE_INIT;
    module->xstart = JAS_MAX(types_size->tilexoff +
                                 samples_per_pixel * types_size->tilewidth,
                             types_size->xstart);
    module->ystart =
        JAS_MAX(types_size->tileyoff + number_pixels * types_size->tileheight,
                types_size->ystart);
    module->xend = JAS_MIN(types_size->tilexoff +
                               (samples_per_pixel + 1) * types_size->tilewidth,
                           types_size->xend);
    module->yend = JAS_MIN(types_size->tileyoff +
                               (number_pixels + 1) * types_size->tileheight,
                           types_size->yend);
    module->numparts = 0;
    module->partno = 0;
    module->pkthdrstream = 0;
    module->pkthdrstreampos = 0;
    module->pptstab = 0;
    module->cp = 0;
    module->pi = 0;
    if (!(module->tcomps =
              jas_alloc2(types_size->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (src_size = 0, sbuf = types_size->cmpts, signature = module->tcomps;
         types_size->numcomps > src_size; ++src_size, ++sbuf, ++signature) {
      signature->rlvls = 0;
      signature->numrlvls = 0;
      signature->data = 0;
      signature->xstart = JPC_CEILDIV(module->xstart, sbuf->hstep);
      signature->ystart = JPC_CEILDIV(module->ystart, sbuf->vstep);
      signature->xend = JPC_CEILDIV(module->xend, sbuf->hstep);
      signature->yend = JPC_CEILDIV(module->yend, sbuf->vstep);
      signature->tsfb = 0;
    }
    ++palette, ++module;
  }
  types_size->pkthdrstreams = 0; /* We should expect to encounter other main
header marker segments or an SOT marker segment next. */
  types_size->state = JPC_MH;
  return 0;
}