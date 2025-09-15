static void opj_get_encoding_parameters(const opj_image_t *off,
                                        const opj_cp_t *p_cp,
                                        OPJ_UINT32 p_tileno, OPJ_INT32 *,
                                        OPJ_INT32 *user, OPJ_INT32 *obj,
                                        OPJ_INT32 *p_ty1, OPJ_UINT32 *sequence,
                                        OPJ_UINT32 *p_dy_min, OPJ_UINT32 *rs,
                                        OPJ_UINT32 *p_max_res) { /* loop */
  OPJ_UINT32 compno, resno;                                      /* pointers */
  const opj_tcp_t *l_tcp = 00;
  const opj_tccp_t *l_tccp = 00;
  const opj_image_comp_t *src_size = 00; /* position in x and y of tile */
  OPJ_UINT32 net, q; /* non-corrected (in regard to image offset) tile offset */
  OPJ_UINT32 offset, tv_sec; /* preconditions */
  assert(p_cp != 00);
  assert(off != 00);
  assert(p_tileno < p_cp->tw * p_cp->th); /* initializations */
  l_tcp = &p_cp->tcps[p_tileno];
  src_size = off->comps;
  l_tccp = l_tcp->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx
                            and dy */
  net = p_tileno % p_cp->tw;
  q = p_tileno / p_cp->tw; /* find extent of tile */
  offset =
      p_cp->tx0 +
      net * p_cp->tdx; /* can't be greater than p_image->x1 so won't overflow */
  * = (OPJ_INT32)opj_uint_max(offset, off->x0);
  *user = (OPJ_INT32)opj_uint_min(opj_uint_adds(offset, p_cp->tdx), off->x1);
  tv_sec =
      p_cp->ty0 +
      q * p_cp->tdy; /* can't be greater than p_image->y1 so won't overflow */
  *obj = (OPJ_INT32)opj_uint_max(tv_sec, off->y0);
  *p_ty1 =
      (OPJ_INT32)opj_uint_min(opj_uint_adds(tv_sec, p_cp->tdy),
                              off->y1); /* max precision is 0 (can only grow) */
  *rs = 0;
  *p_max_res = 0; /* take the largest value for dx_min and dy_min */
  *sequence = 0x7fffffff;
  *p_dy_min = 0x7fffffff;
  for (compno = 0; compno < off->numcomps;
       ++compno) { /* arithmetic variables to calculate */
    OPJ_UINT32 magick;
    OPJ_INT32 l_rx0, l_ry0, input, bits;
    OPJ_INT32 unknown5, zip, l_px1, p_manager;
    OPJ_UINT32 iov, l_pdy;
    OPJ_UINT32 tmp2, l_ph;
    OPJ_UINT32 l_product;
    OPJ_INT32 l_tcx0, st, l_tcx1, l_tcy1;
    l_tcx0 = opj_int_ceildiv(*, (OPJ_INT32)src_size->dx);
    st = opj_int_ceildiv(*obj, (OPJ_INT32)src_size->dy);
    l_tcx1 = opj_int_ceildiv(*user, (OPJ_INT32)src_size->dx);
    l_tcy1 = opj_int_ceildiv(*p_ty1, (OPJ_INT32)src_size->dy);
    if (l_tccp->numresolutions > *p_max_res) {
      *p_max_res = l_tccp->numresolutions;
    } /* use custom size for precincts */
    for (resno = 0; resno < l_tccp->numresolutions; ++resno) {
      OPJ_UINT32 l_dx, tid; /* precinct width and height */
      iov = l_tccp->prcw[resno];
      l_pdy = l_tccp->prch[resno];
      l_dx = src_size->dx * (1u << (iov + l_tccp->numresolutions - 1 - resno));
      tid = src_size->dy * (1u << (l_pdy + l_tccp->numresolutions - 1 -
                                   resno)); /* take the minimum size for dx for
                                               each comp and resolution */
      *sequence = opj_uint_min(*sequence, l_dx);
      *p_dy_min =
          opj_uint_min(*p_dy_min, tid); /* various calculations of extents */
      magick = l_tccp->numresolutions - 1 - resno;
      l_rx0 = opj_int_ceildivpow2(l_tcx0, (OPJ_INT32)magick);
      l_ry0 = opj_int_ceildivpow2(st, (OPJ_INT32)magick);
      input = opj_int_ceildivpow2(l_tcx1, (OPJ_INT32)magick);
      bits = opj_int_ceildivpow2(l_tcy1, (OPJ_INT32)magick);
      unknown5 = opj_int_floordivpow2(l_rx0, (OPJ_INT32)iov) << iov;
      zip = opj_int_floordivpow2(l_ry0, (OPJ_INT32)l_pdy) << l_pdy;
      l_px1 = opj_int_ceildivpow2(input, (OPJ_INT32)iov) << iov;
      p_manager = opj_int_ceildivpow2(bits, (OPJ_INT32)l_pdy) << l_pdy;
      tmp2 = (l_rx0 == input) ? 0 : (OPJ_UINT32)((l_px1 - unknown5) >> iov);
      l_ph = (l_ry0 == bits) ? 0 : (OPJ_UINT32)((p_manager - zip) >> l_pdy);
      l_product = tmp2 * l_ph; /* update precision */
      if (l_product > *rs) {
        *rs = l_product;
      }
    }
    ++src_size;
    ++l_tccp;
  }
}