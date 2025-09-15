static void opj_get_encoding_parameters(const opj_image_t *map,
                                        const opj_cp_t *server, OPJ_UINT32 sv,
                                        OPJ_INT32 *number, OPJ_INT32 *palette,
                                        OPJ_INT32 *next, OPJ_INT32 *dummy,
                                        OPJ_UINT32 *attr, OPJ_UINT32 *flags,
                                        OPJ_UINT32 *depth,
                                        OPJ_UINT32 *override) { /* loop */
  OPJ_UINT32 height, p_cp;                                      /* pointers */
  const opj_tcp_t *runes = 00;
  const opj_tccp_t *sample_size = 00;
  const opj_image_comp_t *field = 00; /* position in x and y of tile */
  OPJ_UINT32 parent,
      param; /* non-corrected (in regard to image offset) tile offset */
  OPJ_UINT32 pat, pages; /* preconditions */
  assert(server != 00);
  assert(map != 00);
  assert(sv < server->tw * server->th); /* initializations */
  runes = &server->tcps[sv];
  field = map->comps;
  sample_size = runes->tccps; /* here calculation of tx0, tx1, ty0, ty1,
                                 maxprec, dx and dy */
  parent = sv % server->tw;
  param = sv / server->tw; /* find extent of tile */
  pat =
      server->tx0 +
      parent *
          server->tdx; /* can't be greater than p_image->x1 so won't overflow */
  *number = (OPJ_INT32)opj_uint_max(pat, map->x0);
  *palette = (OPJ_INT32)opj_uint_min(opj_uint_adds(pat, server->tdx), map->x1);
  pages =
      server->ty0 +
      param *
          server->tdy; /* can't be greater than p_image->y1 so won't overflow */
  *next = (OPJ_INT32)opj_uint_max(pages, map->y0);
  *dummy =
      (OPJ_INT32)opj_uint_min(opj_uint_adds(pages, server->tdy),
                              map->y1); /* max precision is 0 (can only grow) */
  *depth = 0;
  *override = 0; /* take the largest value for dx_min and dy_min */
  *attr = 0x7fffffff;
  *flags = 0x7fffffff;
  for (height = 0; height < map->numcomps;
       ++height) { /* arithmetic variables to calculate */
    OPJ_UINT32 number_pixels;
    OPJ_INT32 red_primary, version, ret, inode;
    OPJ_INT32 stats, rpx, cid, sock;
    OPJ_UINT32 compression, tile_width;
    OPJ_UINT32 reg, output_len;
    OPJ_UINT32 den;
    OPJ_INT32 unique_file, verbose, top, pixels;
    unique_file = opj_int_ceildiv(*number, (OPJ_INT32)field->dx);
    verbose = opj_int_ceildiv(*next, (OPJ_INT32)field->dy);
    top = opj_int_ceildiv(*palette, (OPJ_INT32)field->dx);
    pixels = opj_int_ceildiv(*dummy, (OPJ_INT32)field->dy);
    if (sample_size->numresolutions > *override) {
      *override = sample_size->numresolutions;
    } /* use custom size for precincts */
    for (p_cp = 0; p_cp < sample_size->numresolutions; ++p_cp) {
      OPJ_UINT32 metadata, one; /* precinct width and height */
      compression = sample_size->prcw[p_cp];
      tile_width = sample_size->prch[p_cp];
      metadata = field->dx *
                 (1u << (compression + sample_size->numresolutions - 1 - p_cp));
      one = field->dy * (1u << (tile_width + sample_size->numresolutions - 1 -
                                p_cp)); /* take the minimum size for dx for each
                                           comp and resolution */
      *attr = opj_uint_min(*attr, metadata);
      *flags = opj_uint_min(*flags, one); /* various calculations of extents */
      number_pixels = sample_size->numresolutions - 1 - p_cp;
      red_primary = opj_int_ceildivpow2(unique_file, (OPJ_INT32)number_pixels);
      version = opj_int_ceildivpow2(verbose, (OPJ_INT32)number_pixels);
      ret = opj_int_ceildivpow2(top, (OPJ_INT32)number_pixels);
      inode = opj_int_ceildivpow2(pixels, (OPJ_INT32)number_pixels);
      stats = opj_int_floordivpow2(red_primary, (OPJ_INT32)compression)
              << compression;
      rpx = opj_int_floordivpow2(version, (OPJ_INT32)tile_width) << tile_width;
      cid = opj_int_ceildivpow2(ret, (OPJ_INT32)compression) << compression;
      sock = opj_int_ceildivpow2(inode, (OPJ_INT32)tile_width) << tile_width;
      reg =
          (red_primary == ret) ? 0 : (OPJ_UINT32)((cid - stats) >> compression);
      output_len =
          (version == inode) ? 0 : (OPJ_UINT32)((sock - rpx) >> tile_width);
      den = reg * output_len; /* update precision */
      if (den > *depth) {
        *depth = den;
      }
    }
    ++field;
    ++sample_size;
  }
}