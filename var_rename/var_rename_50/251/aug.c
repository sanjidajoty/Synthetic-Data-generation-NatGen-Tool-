static void opj_get_encoding_parameters(const opj_image_t *p_image,
                                        const opj_cp_t *p_cp,
                                        OPJ_UINT32 p_tileno, OPJ_INT32 *p_tx0,
                                        OPJ_INT32 *p_tx1, OPJ_INT32 *types_size,
                                        OPJ_INT32 *p_ty1, OPJ_UINT32 *nbytes,
                                        OPJ_UINT32 *p_dy_min, OPJ_UINT32 *pixel,
                                        OPJ_UINT32 *p_max_res) { /* loop */
  OPJ_UINT32 pair, x;                                            /* pointers */
  const opj_tcp_t *param = 00;
  const opj_tccp_t *l_tccp = 00;
  const opj_image_comp_t *index = 00; /* position in x and y of tile */
  OPJ_UINT32 p, q;                    /* preconditions */
  assert(p_cp != 00);
  assert(p_image != 00);
  assert(p_tileno < p_cp->tw * p_cp->th); /* initializations */
  param = &p_cp->tcps[p_tileno];
  index = p_image->comps;
  l_tccp = param->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx
                            and dy */
  p = p_tileno % p_cp->tw;
  q = p_tileno / p_cp->tw; /* find extent of tile */
  *p_tx0 = opj_int_max((OPJ_INT32)(p_cp->tx0 + p * p_cp->tdx),
                       (OPJ_INT32)p_image->x0);
  *p_tx1 = opj_int_min((OPJ_INT32)(p_cp->tx0 + (p + 1) * p_cp->tdx),
                       (OPJ_INT32)p_image->x1);
  *types_size = opj_int_max((OPJ_INT32)(p_cp->ty0 + q * p_cp->tdy),
                            (OPJ_INT32)p_image->y0);
  *p_ty1 = opj_int_min(
      (OPJ_INT32)(p_cp->ty0 + (q + 1) * p_cp->tdy),
      (OPJ_INT32)p_image->y1); /* max precision is 0 (can only grow) */
  *pixel = 0;
  *p_max_res = 0; /* take the largest value for dx_min and dy_min */
  *nbytes = 0x7fffffff;
  *p_dy_min = 0x7fffffff;
  for (pair = 0; pair < p_image->numcomps;
       ++pair) { /* arithmetic variables to calculate */
    OPJ_UINT32 pi;
    OPJ_INT32 l_rx0, unknown3, debug, uint32_t;
    OPJ_INT32 l_px0, min, l_px1, base;
    OPJ_UINT32 compact_pixels, l_pdy;
    OPJ_UINT32 to, sym;
    OPJ_UINT32 l_product;
    OPJ_INT32 run, t2, l_tcx1, l_tcy1;
    run = opj_int_ceildiv(*p_tx0, (OPJ_INT32)index->dx);
    t2 = opj_int_ceildiv(*types_size, (OPJ_INT32)index->dy);
    l_tcx1 = opj_int_ceildiv(*p_tx1, (OPJ_INT32)index->dx);
    l_tcy1 = opj_int_ceildiv(*p_ty1, (OPJ_INT32)index->dy);
    if (l_tccp->numresolutions > *p_max_res) {
      *p_max_res = l_tccp->numresolutions;
    } /* use custom size for precincts */
    for (x = 0; x < l_tccp->numresolutions; ++x) {
      OPJ_UINT32 l_dx, suffix_len; /* precinct width and height */
      compact_pixels = l_tccp->prcw[x];
      l_pdy = l_tccp->prch[x];
      l_dx =
          index->dx * (1u << (compact_pixels + l_tccp->numresolutions - 1 - x));
      suffix_len = index->dy * (1u << (l_pdy + l_tccp->numresolutions - 1 -
                                       x)); /* take the minimum size for dx for
                                               each comp and resolution */
      *nbytes = opj_uint_min(*nbytes, l_dx);
      *p_dy_min = opj_uint_min(
          *p_dy_min, suffix_len); /* various calculations of extents */
      pi = l_tccp->numresolutions - 1 - x;
      l_rx0 = opj_int_ceildivpow2(run, (OPJ_INT32)pi);
      unknown3 = opj_int_ceildivpow2(t2, (OPJ_INT32)pi);
      debug = opj_int_ceildivpow2(l_tcx1, (OPJ_INT32)pi);
      uint32_t = opj_int_ceildivpow2(l_tcy1, (OPJ_INT32)pi);
      l_px0 = opj_int_floordivpow2(l_rx0, (OPJ_INT32)compact_pixels)
              << compact_pixels;
      min = opj_int_floordivpow2(unknown3, (OPJ_INT32)l_pdy) << l_pdy;
      l_px1 = opj_int_ceildivpow2(debug, (OPJ_INT32)compact_pixels)
              << compact_pixels;
      base = opj_int_ceildivpow2(uint32_t, (OPJ_INT32)l_pdy) << l_pdy;
      to = (l_rx0 == debug) ? 0
                            : (OPJ_UINT32)((l_px1 - l_px0) >> compact_pixels);
      sym = (unknown3 == uint32_t) ? 0 : (OPJ_UINT32)((base - min) >> l_pdy);
      l_product = to * sym; /* update precision */
      if (l_product > *pixel) {
        *pixel = l_product;
      }
    }
    ++index;
    ++l_tccp;
  }
}