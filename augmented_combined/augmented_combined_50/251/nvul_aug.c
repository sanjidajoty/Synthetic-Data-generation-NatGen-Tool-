static void opj_get_encoding_parameters(
    const opj_image_t *p_image, const opj_cp_t *p_cp, OPJ_UINT32 next_image,
    OPJ_INT32 *read_property, OPJ_INT32 *minlen, OPJ_INT32 *p_ty0,
    OPJ_INT32 *text, OPJ_UINT32 *p_dx_min, OPJ_UINT32 *p_dy_min,
    OPJ_UINT32 *pages, OPJ_UINT32 *p_max_res) { /* loop */
  OPJ_UINT32 compno, proc;                      /* pointers */
  const opj_tcp_t *l_tcp = 00;
  const opj_tccp_t *number_colors = 00;
  const opj_image_comp_t *notification = 00; /* position in x and y of tile */
  OPJ_UINT32 p,
      entries; /* non-corrected (in regard to image offset) tile offset */
  OPJ_UINT32 l_tx0, opt; /* preconditions */
  assert(00 != p_cp);
  assert(00 != p_image);
  assert(p_cp->tw * p_cp->th > next_image); /* initializations */
  l_tcp = &p_cp->tcps[next_image];
  notification = p_image->comps;
  number_colors = l_tcp->tccps; /* here calculation of tx0, tx1, ty0, ty1,
maxprec, dx and dy */
  p = next_image % p_cp->tw;
  entries = next_image / p_cp->tw; /* find extent of tile */
  l_tx0 =
      p_cp->tx0 +
      p * p_cp->tdx; /* can't be greater than p_image->x1 so won't overflow */
  *read_property = (OPJ_INT32)opj_uint_max(l_tx0, p_image->x0);
  *minlen =
      (OPJ_INT32)opj_uint_min(opj_uint_adds(l_tx0, p_cp->tdx), p_image->x1);
  opt = p_cp->ty0 +
        entries *
            p_cp->tdy; /* can't be greater than p_image->y1 so won't overflow */
  *p_ty0 = (OPJ_INT32)opj_uint_max(opt, p_image->y0);
  *text = (OPJ_INT32)opj_uint_min(
      opj_uint_adds(opt, p_cp->tdy),
      p_image->y1); /* max precision is 0 (can only grow) */
  *pages = 0;
  *p_max_res = 0; /* take the largest value for dx_min and dy_min */
  *p_dx_min = 0x7fffffff;
  *p_dy_min = 0x7fffffff;
  for (compno = 0; p_image->numcomps > compno;
       ++compno) { /* arithmetic variables to calculate */
    OPJ_UINT32 xid;
    OPJ_INT32 regs, l_ry0, channel, uid;
    OPJ_INT32 output, l_py0, attr, py1;
    OPJ_UINT32 e, type;
    OPJ_UINT32 anal, cp;
    OPJ_UINT32 l_product;
    OPJ_INT32 l_tcx0, l_tcy0, l_tcx1, l_tcy1;
    l_tcx0 = opj_int_ceildiv(*read_property, (OPJ_INT32)notification->dx);
    l_tcy0 = opj_int_ceildiv(*p_ty0, (OPJ_INT32)notification->dy);
    l_tcx1 = opj_int_ceildiv(*minlen, (OPJ_INT32)notification->dx);
    l_tcy1 = opj_int_ceildiv(*text, (OPJ_INT32)notification->dy);
    if (*p_max_res < number_colors->numresolutions) {
      *p_max_res = number_colors->numresolutions;
    } /* use custom size for precincts */
    proc = 0;
    while (proc < number_colors->numresolutions) {
      OPJ_UINT32 l_dx, l_dy; /* precinct width and height */
      e = number_colors->prcw[proc];
      type = number_colors->prch[proc];
      l_dx = notification->dx *
             (1u << (e + number_colors->numresolutions - 1 - proc));
      l_dy = notification->dy *
             (1u << (type + number_colors->numresolutions - 1 - proc)); /* take
the minimum size for dx for each comp and resolution */
      *p_dx_min = opj_uint_min(*p_dx_min, l_dx);
      *p_dy_min =
          opj_uint_min(*p_dy_min, l_dy); /* various calculations of extents */
      xid = number_colors->numresolutions - 1 - proc;
      regs = opj_int_ceildivpow2(l_tcx0, (OPJ_INT32)xid);
      l_ry0 = opj_int_ceildivpow2(l_tcy0, (OPJ_INT32)xid);
      channel = opj_int_ceildivpow2(l_tcx1, (OPJ_INT32)xid);
      uid = opj_int_ceildivpow2(l_tcy1, (OPJ_INT32)xid);
      output = opj_int_floordivpow2(regs, (OPJ_INT32)e) << e;
      l_py0 = opj_int_floordivpow2(l_ry0, (OPJ_INT32)type) << type;
      attr = opj_int_ceildivpow2(channel, (OPJ_INT32)e) << e;
      py1 = opj_int_ceildivpow2(uid, (OPJ_INT32)type) << type;
      anal = (regs == channel) ? 0 : (OPJ_UINT32)((attr - output) >> e);
      cp = (l_ry0 == uid) ? 0 : (OPJ_UINT32)((py1 - l_py0) >> type);
      l_product = anal * cp; /* update precision */
      if (l_product > *pages) {
        *pages = l_product;
      }
      ++proc;
    }
    ++notification;
    ++number_colors;
  }
}