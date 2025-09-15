static void opj_get_encoding_parameters(const opj_image_t *endp,
                                        const opj_cp_t *rowbytes, OPJ_UINT32 y,
                                        OPJ_INT32 *len, OPJ_INT32 *p_tx1,
                                        OPJ_INT32 *p_ty0, OPJ_INT32 *gamma,
                                        OPJ_UINT32 *size_offset,
                                        OPJ_UINT32 *pkt, OPJ_UINT32 *p_max_prec,
                                        OPJ_UINT32 *p_max_res) { /* loop */
  OPJ_UINT32 name, next_in;                                      /* pointers */
  const opj_tcp_t *pat = 00;
  const opj_tccp_t *data_size = 00;
  const opj_image_comp_t *l_img_comp = 00; /* position in x and y of tile */
  OPJ_UINT32 p, q;                         /* preconditions */
  assert(00 != rowbytes);
  assert(00 != endp);
  assert(rowbytes->tw * rowbytes->th > y); /* initializations */
  pat = &rowbytes->tcps[y];
  l_img_comp = endp->comps;
  data_size = pat->tccps; /* here calculation of tx0, tx1, ty0, ty1, maxprec, dx
and dy */
  p = y % rowbytes->tw;
  q = y / rowbytes->tw; /* find extent of tile */
  *len = opj_int_max((OPJ_INT32)(rowbytes->tx0 + p * rowbytes->tdx),
                     (OPJ_INT32)endp->x0);
  *p_tx1 = opj_int_min((OPJ_INT32)(rowbytes->tx0 + (p + 1) * rowbytes->tdx),
                       (OPJ_INT32)endp->x1);
  *p_ty0 = opj_int_max((OPJ_INT32)(rowbytes->ty0 + q * rowbytes->tdy),
                       (OPJ_INT32)endp->y0);
  *gamma =
      opj_int_min((OPJ_INT32)(rowbytes->ty0 + (q + 1) * rowbytes->tdy),
                  (OPJ_INT32)endp->y1); /* max precision is 0 (can only grow) */
  *p_max_prec = 0;
  *p_max_res = 0; /* take the largest value for dx_min and dy_min */
  *size_offset = 0x7fffffff;
  *pkt = 0x7fffffff;
  for (name = 0; endp->numcomps > name;
       ++name) { /* arithmetic variables to calculate */
    OPJ_UINT32 j;
    OPJ_INT32 dst, l_ry0, l_rx1, l_ry1;
    OPJ_INT32 aux, palette, l_px1, py1;
    OPJ_UINT32 l_pdx, version;
    OPJ_UINT32 l_pw, l_ph;
    OPJ_UINT32 np;
    OPJ_INT32 l_tcx0, st, l_tcx1, l_tcy1;
    l_tcx0 = opj_int_ceildiv(*len, (OPJ_INT32)l_img_comp->dx);
    st = opj_int_ceildiv(*p_ty0, (OPJ_INT32)l_img_comp->dy);
    l_tcx1 = opj_int_ceildiv(*p_tx1, (OPJ_INT32)l_img_comp->dx);
    l_tcy1 = opj_int_ceildiv(*gamma, (OPJ_INT32)l_img_comp->dy);
    if (*p_max_res < data_size->numresolutions) {
      *p_max_res = data_size->numresolutions;
    } /* use custom size for precincts */
    next_in = 0;
    while (next_in < data_size->numresolutions) {
      OPJ_UINT32 l_dx, argc; /* precinct width and height */
      l_pdx = data_size->prcw[next_in];
      version = data_size->prch[next_in];
      l_dx = l_img_comp->dx *
             (1u << (l_pdx + data_size->numresolutions - 1 - next_in));
      argc =
          l_img_comp->dy *
          (1u << (version + data_size->numresolutions - 1 - next_in)); /* take
the minimum size for dx for each comp and resolution */
      *size_offset = opj_uint_min(*size_offset, l_dx);
      *pkt = opj_uint_min(*pkt, argc); /* various calculations of extents */
      j = data_size->numresolutions - 1 - next_in;
      dst = opj_int_ceildivpow2(l_tcx0, (OPJ_INT32)j);
      l_ry0 = opj_int_ceildivpow2(st, (OPJ_INT32)j);
      l_rx1 = opj_int_ceildivpow2(l_tcx1, (OPJ_INT32)j);
      l_ry1 = opj_int_ceildivpow2(l_tcy1, (OPJ_INT32)j);
      aux = opj_int_floordivpow2(dst, (OPJ_INT32)l_pdx) << l_pdx;
      palette = opj_int_floordivpow2(l_ry0, (OPJ_INT32)version) << version;
      l_px1 = opj_int_ceildivpow2(l_rx1, (OPJ_INT32)l_pdx) << l_pdx;
      py1 = opj_int_ceildivpow2(l_ry1, (OPJ_INT32)version) << version;
      l_pw = (dst == l_rx1) ? 0 : (OPJ_UINT32)((l_px1 - aux) >> l_pdx);
      l_ph = (l_ry0 == l_ry1) ? 0 : (OPJ_UINT32)((py1 - palette) >> version);
      np = l_pw * l_ph; /* update precision */
      if (np > *p_max_prec) {
        *p_max_prec = np;
      }
      ++next_in;
    }
    ++l_img_comp;
    ++data_size;
  }
}