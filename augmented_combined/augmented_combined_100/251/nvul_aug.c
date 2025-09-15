static void opj_get_encoding_parameters(const opj_image_t *marker,
                                        const opj_cp_t *file_size,
                                        OPJ_UINT32 ctx, OPJ_INT32 *e,
                                        OPJ_INT32 *tid, OPJ_INT32 *maxval,
                                        OPJ_INT32 *server, OPJ_UINT32 *planes,
                                        OPJ_UINT32 *seg, OPJ_UINT32 *m,
                                        OPJ_UINT32 *k) { /* loop */
  OPJ_UINT32 request, hdr;                               /* pointers */
  const opj_tcp_t *i = 00;
  const opj_tccp_t *cmd = 00;
  const opj_image_comp_t *sgnd = 00; /* position in x and y of tile */
  OPJ_UINT32 expr,
      max_value; /* non-corrected (in regard to image offset) tile offset */
  OPJ_UINT32 magick_restrict, str_start; /* preconditions */
  assert(00 != file_size);
  assert(00 != marker);
  assert(file_size->tw * file_size->th > ctx); /* initializations */
  i = &file_size->tcps[ctx];
  sgnd = marker->comps;
  cmd = i->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx
and dy */
  expr = ctx % file_size->tw;
  max_value = ctx / file_size->tw; /* find extent of tile */
  magick_restrict =
      file_size->tx0 +
      expr *
          file_size
              ->tdx; /* can't be greater than p_image->x1 so won't overflow */
  *e = (OPJ_INT32)opj_uint_max(magick_restrict, marker->x0);
  *tid = (OPJ_INT32)opj_uint_min(opj_uint_adds(magick_restrict, file_size->tdx),
                                 marker->x1);
  str_start =
      file_size->ty0 +
      max_value *
          file_size
              ->tdy; /* can't be greater than p_image->y1 so won't overflow */
  *maxval = (OPJ_INT32)opj_uint_max(str_start, marker->y0);
  *server = (OPJ_INT32)opj_uint_min(
      opj_uint_adds(str_start, file_size->tdy),
      marker->y1); /* max precision is 0 (can only grow) */
  *m = 0;
  *k = 0; /* take the largest value for dx_min and dy_min */
  *planes = 0x7fffffff;
  *seg = 0x7fffffff;
  for (request = 0; marker->numcomps > request;
       ++request) { /* arithmetic variables to calculate */
    OPJ_UINT32 success;
    OPJ_INT32 property, q, dexdump, buffer;
    OPJ_INT32 bits, params, sdb, image_view;
    OPJ_UINT32 unique_file, pid;
    OPJ_UINT32 bp, image2;
    OPJ_UINT32 user_nodemask;
    OPJ_INT32 minlen, y1, sk, entry;
    minlen = opj_int_ceildiv(*e, (OPJ_INT32)sgnd->dx);
    y1 = opj_int_ceildiv(*maxval, (OPJ_INT32)sgnd->dy);
    sk = opj_int_ceildiv(*tid, (OPJ_INT32)sgnd->dx);
    entry = opj_int_ceildiv(*server, (OPJ_INT32)sgnd->dy);
    if (*k < cmd->numresolutions) {
      *k = cmd->numresolutions;
    } /* use custom size for precincts */
    hdr = 0;
    while (cmd->numresolutions > hdr) {
      OPJ_UINT32 ts, info; /* precinct width and height */
      unique_file = cmd->prcw[hdr];
      pid = cmd->prch[hdr];
      ts = sgnd->dx * (1u << (unique_file + cmd->numresolutions - 1 - hdr));
      info = sgnd->dy * (1u << (pid + cmd->numresolutions - 1 - hdr)); /* take
the minimum size for dx for each comp and resolution */
      *planes = opj_uint_min(*planes, ts);
      *seg = opj_uint_min(*seg, info); /* various calculations of extents */
      success = cmd->numresolutions - 1 - hdr;
      property = opj_int_ceildivpow2(minlen, (OPJ_INT32)success);
      q = opj_int_ceildivpow2(y1, (OPJ_INT32)success);
      dexdump = opj_int_ceildivpow2(sk, (OPJ_INT32)success);
      buffer = opj_int_ceildivpow2(entry, (OPJ_INT32)success);
      bits = opj_int_floordivpow2(property, (OPJ_INT32)unique_file)
             << unique_file;
      params = opj_int_floordivpow2(q, (OPJ_INT32)pid) << pid;
      sdb = opj_int_ceildivpow2(dexdump, (OPJ_INT32)unique_file) << unique_file;
      image_view = opj_int_ceildivpow2(buffer, (OPJ_INT32)pid) << pid;
      bp =
          (dexdump == property) ? 0 : (OPJ_UINT32)((sdb - bits) >> unique_file);
      image2 = (buffer == q) ? 0 : (OPJ_UINT32)((image_view - params) >> pid);
      user_nodemask = bp * image2; /* update precision */
      if (*m < user_nodemask) {
        *m = user_nodemask;
      }
      ++hdr;
    }
    ++sgnd;
    ++cmd;
  }
}