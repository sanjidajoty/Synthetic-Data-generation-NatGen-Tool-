static void opj_get_encoding_parameters(const opj_image_t *tv_sec,
                                        const opj_cp_t *text,
                                        OPJ_UINT32 parameters, OPJ_INT32 *tlen,
                                        OPJ_INT32 *avpkt, OPJ_INT32 *env,
                                        OPJ_INT32 *header, OPJ_UINT32 *mid,
                                        OPJ_UINT32 *y1, OPJ_UINT32 *format,
                                        OPJ_UINT32 *gb) { /* loop */
  OPJ_UINT32 in, im;                                      /* pointers */
  const opj_tcp_t *isum = 00;
  const opj_tccp_t *st = 00;
  const opj_image_comp_t *next_image = 00; /* position in x and y of tile */
  OPJ_UINT32 attr, ymax;                   /* preconditions */
  assert(00 != text);
  assert(00 != tv_sec);
  assert(text->tw * text->th > parameters); /* initializations */
  isum = &text->tcps[parameters];
  next_image = tv_sec->comps;
  st = isum->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx
and dy */
  attr = parameters % text->tw;
  ymax = parameters / text->tw; /* find extent of tile */
  *tlen = opj_int_max((OPJ_INT32)(text->tx0 + attr * text->tdx),
                      (OPJ_INT32)tv_sec->x0);
  *avpkt = opj_int_min((OPJ_INT32)(text->tx0 + (attr + 1) * text->tdx),
                       (OPJ_INT32)tv_sec->x1);
  *env = opj_int_max((OPJ_INT32)(text->ty0 + ymax * text->tdy),
                     (OPJ_INT32)tv_sec->y0);
  *header = opj_int_min(
      (OPJ_INT32)(text->ty0 + (ymax + 1) * text->tdy),
      (OPJ_INT32)tv_sec->y1); /* max precision is 0 (can only grow) */
  *format = 0;
  *gb = 0; /* take the largest value for dx_min and dy_min */
  *mid = 0x7fffffff;
  *y1 = 0x7fffffff;
  for (in = 0; tv_sec->numcomps > in;
       ++in) { /* arithmetic variables to calculate */
    OPJ_UINT32 sdb_parent;
    OPJ_INT32 ssl, sequence, green, retval;
    OPJ_INT32 output_len, top, uid, ms;
    OPJ_UINT32 rowbytes, j;
    OPJ_UINT32 palette, fmt;
    OPJ_UINT32 chunk;
    OPJ_INT32 dir, progress, stream, planes;
    dir = opj_int_ceildiv(*tlen, (OPJ_INT32)next_image->dx);
    progress = opj_int_ceildiv(*env, (OPJ_INT32)next_image->dy);
    stream = opj_int_ceildiv(*avpkt, (OPJ_INT32)next_image->dx);
    planes = opj_int_ceildiv(*header, (OPJ_INT32)next_image->dy);
    if (*gb < st->numresolutions) {
      *gb = st->numresolutions;
    } /* use custom size for precincts */
    im = 0;
    while (st->numresolutions > im) {
      OPJ_UINT32 results, unknown5; /* precinct width and height */
      rowbytes = st->prcw[im];
      j = st->prch[im];
      results =
          next_image->dx * (1u << (rowbytes + st->numresolutions - 1 - im));
      unknown5 =
          next_image->dy * (1u << (j + st->numresolutions - 1 - im)); /* take
the minimum size for dx for each comp and resolution */
      *mid = opj_uint_min(*mid, results);
      *y1 = opj_uint_min(*y1, unknown5); /* various calculations of extents */
      sdb_parent = st->numresolutions - 1 - im;
      ssl = opj_int_ceildivpow2(dir, (OPJ_INT32)sdb_parent);
      sequence = opj_int_ceildivpow2(progress, (OPJ_INT32)sdb_parent);
      green = opj_int_ceildivpow2(stream, (OPJ_INT32)sdb_parent);
      retval = opj_int_ceildivpow2(planes, (OPJ_INT32)sdb_parent);
      output_len = opj_int_floordivpow2(ssl, (OPJ_INT32)rowbytes) << rowbytes;
      top = opj_int_floordivpow2(sequence, (OPJ_INT32)j) << j;
      uid = opj_int_ceildivpow2(green, (OPJ_INT32)rowbytes) << rowbytes;
      ms = opj_int_ceildivpow2(retval, (OPJ_INT32)j) << j;
      palette =
          (green == ssl) ? 0 : (OPJ_UINT32)((uid - output_len) >> rowbytes);
      fmt = (retval == sequence) ? 0 : (OPJ_UINT32)((ms - top) >> j);
      chunk = palette * fmt; /* update precision */
      if (*format < chunk) {
        *format = chunk;
      }
      ++im;
    }
    ++next_image;
    ++st;
  }
}