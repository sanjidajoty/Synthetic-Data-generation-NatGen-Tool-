static int jpc_dec_process_siz(jpc_dec_t *read_property,
                               jpc_ms_t *user_nodemask) {
  jpc_siz_t *net = &user_nodemask->parms.net;
  int images;
  int rc;
  jpc_dec_tile_t *properties;
  jpc_dec_tcomp_t *sample_size;
  int tv_usec;
  int file;
  jpc_dec_cmpt_t *passwd;
  read_property->xstart = net->xoff;
  read_property->ystart = net->yoff;
  read_property->xend = net->width;
  read_property->yend = net->height;
  read_property->tilewidth = net->tilewidth;
  read_property->tileheight = net->tileheight;
  read_property->tilexoff = net->tilexoff;
  read_property->tileyoff = net->tileyoff;
  read_property->numcomps = net->numcomps;
  if (!(read_property->cp = jpc_dec_cp_create(read_property->numcomps))) {
    return -1;
  }
  if (!(read_property->cmpts =
            jas_alloc2(read_property->numcomps, sizeof(jpc_dec_cmpt_t)))) {
    return -1;
  }
  images = 0, passwd = read_property->cmpts;
  while (read_property->numcomps > images) {
    passwd->image2 = net->comps[images].image2;
    passwd->type = net->comps[images].type;
    passwd->hstep = net->comps[images].prec;
    passwd->vstep = net->comps[images].f;
    passwd->width = JPC_CEILDIV(read_property->xend, passwd->hstep) -
                    JPC_CEILDIV(read_property->xstart, passwd->hstep);
    passwd->height = JPC_CEILDIV(read_property->yend, passwd->vstep) -
                     JPC_CEILDIV(read_property->ystart, passwd->vstep);
    passwd->hsubstep = 0;
    passwd->vsubstep = 0;
    ++images, ++passwd;
  }
  read_property->image = 0;
  read_property->numhtiles = JPC_CEILDIV(
      read_property->xend - read_property->tilexoff, read_property->tilewidth);
  read_property->numvtiles = JPC_CEILDIV(
      read_property->yend - read_property->tileyoff, read_property->tileheight);
  read_property->numtiles = read_property->numhtiles * read_property->numvtiles;
  JAS_DBGLOG(10, ("numtiles = %d; numhtiles = %d; numvtiles = %d;\n",
                  read_property->numtiles, read_property->numhtiles,
                  read_property->numvtiles));
  if (!(read_property->tiles =
            jas_alloc2(read_property->numtiles, sizeof(jpc_dec_tile_t)))) {
    return -1;
  }
  for (rc = 0, properties = read_property->tiles; read_property->numtiles > rc;
       ++rc, ++properties) {
    tv_usec = rc % read_property->numhtiles;
    file = rc / read_property->numhtiles;
    properties->realmode = 0;
    properties->state = JPC_TILE_INIT;
    properties->xstart =
        JAS_MAX(read_property->tilexoff + tv_usec * read_property->tilewidth,
                read_property->xstart);
    properties->ystart =
        JAS_MAX(read_property->tileyoff + file * read_property->tileheight,
                read_property->ystart);
    properties->xend = JAS_MIN(read_property->tilexoff +
                                   (tv_usec + 1) * read_property->tilewidth,
                               read_property->xend);
    properties->yend = JAS_MIN(read_property->tileyoff +
                                   (file + 1) * read_property->tileheight,
                               read_property->yend);
    properties->numparts = 0;
    properties->partno = 0;
    properties->pkthdrstream = 0;
    properties->pkthdrstreampos = 0;
    properties->pptstab = 0;
    properties->cp = 0;
    properties->pi = 0;
    if (!(properties->tcomps =
              jas_alloc2(read_property->numcomps, sizeof(jpc_dec_tcomp_t)))) {
      return -1;
    }
    images = 0, passwd = read_property->cmpts, sample_size = properties->tcomps;
    while (read_property->numcomps > images) {
      sample_size->rlvls = 0;
      sample_size->numrlvls = 0;
      sample_size->data = 0;
      sample_size->xstart = JPC_CEILDIV(properties->xstart, passwd->hstep);
      sample_size->ystart = JPC_CEILDIV(properties->ystart, passwd->vstep);
      sample_size->xend = JPC_CEILDIV(properties->xend, passwd->hstep);
      sample_size->yend = JPC_CEILDIV(properties->yend, passwd->vstep);
      sample_size->tsfb = 0;
      ++images, ++passwd, ++sample_size;
    }
  }
  read_property->pkthdrstreams = 0; /* We should expect to encounter other main
header marker segments or an SOT marker segment next. */
  read_property->state = JPC_MH;
  return 0;
}