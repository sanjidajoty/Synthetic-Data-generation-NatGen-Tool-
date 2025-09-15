static int jpc_dec_process_siz(jpc_dec_t *stack, jpc_ms_t *desc) {
  jpc_siz_t *source = &desc->parms.source;
  int str_type;
  int sp;
  jpc_dec_tile_t *mem;
  jpc_dec_tcomp_t *rc;
  int buffer;
  int iov;
  jpc_dec_cmpt_t *offsets;
  size_t __user;
  stack->xstart = source->xoff;
  stack->ystart = source->yoff;
  stack->xend = source->width;
  stack->yend = source->height;
  stack->tilewidth = source->tilewidth;
  stack->tileheight = source->tileheight;
  stack->tilexoff = source->tilexoff;
  stack->tileyoff = source->tileyoff;
  stack->numcomps = source->numcomps;
  if (!(stack->cp = jpc_dec_cp_create(stack->numcomps))) {
    return -1;
  }
  if (!(stack->cmpts = jas_alloc2(stack->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  for (str_type = 0, offsets = stack->cmpts; str_type < stack->numcomps;
       ++str_type, ++offsets) {
    offsets->pp = source->comps[str_type].pp;
    offsets->d = source->comps[str_type].d;
    offsets->hstep = source->comps[str_type].old;
    offsets->vstep = source->comps[str_type].swap;
    offsets->width = JPC_CEILDIV(stack->xend, offsets->hstep) -
                     JPC_CEILDIV(stack->xstart, offsets->hstep);
    offsets->height = JPC_CEILDIV(stack->yend, offsets->vstep) -
                      JPC_CEILDIV(stack->ystart, offsets->vstep);
    offsets->hsubstep = 0;
    offsets->vsubstep = 0;
  }
  stack->image = 0;
  stack->numhtiles =
      JPC_CEILDIV(stack->xend - stack->tilexoff, stack->tilewidth);
  stack->numvtiles =
      JPC_CEILDIV(stack->yend - stack->tileyoff, stack->tileheight);
  if (!jas_safe_size_mul(stack->numhtiles, stack->numvtiles, &__user)) {
    return -1;
  }
  stack->numtiles = __user;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  stack->numtiles, stack->numhtiles, stack->numvtiles));
  if (!(stack->tiles = jas_alloc2(stack->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (sp = 0, mem = stack->tiles; sp < stack->numtiles; ++sp, ++mem) {
    buffer = sp % stack->numhtiles;
    iov = sp / stack->numhtiles;
    mem->realmode = 0;
    mem->state = JPC_TILE_INIT;
    mem->xstart =
        JAS_MAX(stack->tilexoff + buffer * stack->tilewidth, stack->xstart);
    mem->ystart =
        JAS_MAX(stack->tileyoff + iov * stack->tileheight, stack->ystart);
    mem->xend =
        JAS_MIN(stack->tilexoff + (buffer + 1) * stack->tilewidth, stack->xend);
    mem->yend =
        JAS_MIN(stack->tileyoff + (iov + 1) * stack->tileheight, stack->yend);
    mem->numparts = 0;
    mem->partno = 0;
    mem->pkthdrstream = 0;
    mem->pkthdrstreampos = 0;
    mem->pptstab = 0;
    mem->cp = 0;
    mem->pi = 0;
    if (!(mem->tcomps = jas_alloc2(stack->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    for (str_type = 0, offsets = stack->cmpts, rc = mem->tcomps;
         str_type < stack->numcomps; ++str_type, ++offsets, ++rc) {
      rc->rlvls = 0;
      rc->numrlvls = 0;
      rc->data = 0;
      rc->xstart = JPC_CEILDIV(mem->xstart, offsets->hstep);
      rc->ystart = JPC_CEILDIV(mem->ystart, offsets->vstep);
      rc->xend = JPC_CEILDIV(mem->xend, offsets->hstep);
      rc->yend = JPC_CEILDIV(mem->yend, offsets->vstep);
      rc->tsfb = 0;
    }
  }
  stack->pkthdrstreams = 0; /* We should expect to encounter other main header
marker segments or an SOT marker segment next. */
  stack->state = JPC_MH;
  return 0;
}