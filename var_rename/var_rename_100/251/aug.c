static void opj_get_encoding_parameters(
    const opj_image_t *op, const opj_cp_t *offsets, OPJ_UINT32 stack,
    OPJ_INT32 *name, OPJ_INT32 *prog, OPJ_INT32 *pdev, OPJ_INT32 *token,
    OPJ_UINT32 *pixel_value, OPJ_UINT32 *uint64_t, OPJ_UINT32 *buf_size,
    OPJ_UINT32 *threshold_image) { /* loop */
  OPJ_UINT32 vda_name, attr;       /* pointers */
  const opj_tcp_t *__user = 00;
  const opj_tccp_t *z = 00;
  const opj_image_comp_t *mask = 00; /* position in x and y of tile */
  OPJ_UINT32 id, nc;                 /* preconditions */
  assert(offsets != 00);
  assert(op != 00);
  assert(stack < offsets->tw * offsets->th); /* initializations */
  __user = &offsets->tcps[stack];
  mask = op->comps;
  z = __user->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx and
                        dy */
  id = stack % offsets->tw;
  nc = stack / offsets->tw; /* find extent of tile */
  *name = opj_int_max((OPJ_INT32)(offsets->tx0 + id * offsets->tdx),
                      (OPJ_INT32)op->x0);
  *prog = opj_int_min((OPJ_INT32)(offsets->tx0 + (id + 1) * offsets->tdx),
                      (OPJ_INT32)op->x1);
  *pdev = opj_int_max((OPJ_INT32)(offsets->ty0 + nc * offsets->tdy),
                      (OPJ_INT32)op->y0);
  *token =
      opj_int_min((OPJ_INT32)(offsets->ty0 + (nc + 1) * offsets->tdy),
                  (OPJ_INT32)op->y1); /* max precision is 0 (can only grow) */
  *buf_size = 0;
  *threshold_image = 0; /* take the largest value for dx_min and dy_min */
  *pixel_value = 0x7fffffff;
  *uint64_t = 0x7fffffff;
  for (vda_name = 0; vda_name < op->numcomps;
       ++vda_name) { /* arithmetic variables to calculate */
    OPJ_UINT32 sa;
    OPJ_INT32 image_view, exception, type, seg;
    OPJ_INT32 one, val, pirlvl, user;
    OPJ_UINT32 vstart, dev;
    OPJ_UINT32 image, tag;
    OPJ_UINT32 target;
    OPJ_INT32 cid, len, prcvind, maxcount;
    cid = opj_int_ceildiv(*name, (OPJ_INT32)mask->dx);
    len = opj_int_ceildiv(*pdev, (OPJ_INT32)mask->dy);
    prcvind = opj_int_ceildiv(*prog, (OPJ_INT32)mask->dx);
    maxcount = opj_int_ceildiv(*token, (OPJ_INT32)mask->dy);
    if (z->numresolutions > *threshold_image) {
      *threshold_image = z->numresolutions;
    } /* use custom size for precincts */
    for (attr = 0; attr < z->numresolutions; ++attr) {
      OPJ_UINT32 sdb_verdef, class_name; /* precinct width and height */
      vstart = z->prcw[attr];
      dev = z->prch[attr];
      sdb_verdef = mask->dx * (1u << (vstart + z->numresolutions - 1 - attr));
      class_name = mask->dy * (1u << (dev + z->numresolutions - 1 -
                                      attr)); /* take the minimum size for dx
                                                 for each comp and resolution */
      *pixel_value = opj_uint_min(*pixel_value, sdb_verdef);
      *uint64_t = opj_uint_min(
          *uint64_t, class_name); /* various calculations of extents */
      sa = z->numresolutions - 1 - attr;
      image_view = opj_int_ceildivpow2(cid, (OPJ_INT32)sa);
      exception = opj_int_ceildivpow2(len, (OPJ_INT32)sa);
      type = opj_int_ceildivpow2(prcvind, (OPJ_INT32)sa);
      seg = opj_int_ceildivpow2(maxcount, (OPJ_INT32)sa);
      one = opj_int_floordivpow2(image_view, (OPJ_INT32)vstart) << vstart;
      val = opj_int_floordivpow2(exception, (OPJ_INT32)dev) << dev;
      pirlvl = opj_int_ceildivpow2(type, (OPJ_INT32)vstart) << vstart;
      user = opj_int_ceildivpow2(seg, (OPJ_INT32)dev) << dev;
      image = (image_view == type) ? 0 : (OPJ_UINT32)((pirlvl - one) >> vstart);
      tag = (exception == seg) ? 0 : (OPJ_UINT32)((user - val) >> dev);
      target = image * tag; /* update precision */
      if (target > *buf_size) {
        *buf_size = target;
      }
    }
    ++mask;
    ++z;
  }
}