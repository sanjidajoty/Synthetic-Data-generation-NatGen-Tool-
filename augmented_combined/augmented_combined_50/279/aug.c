opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *p_image, opj_cp_t *argc,
                                        OPJ_UINT32 p_tile_no) { /* loop */
  OPJ_UINT32 avpkt;
  OPJ_UINT32 compno,
      pixels; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *l_tmp_data;
  OPJ_UINT32 **tiff; /* encoding prameters to set */
  OPJ_UINT32 ymax;
  OPJ_UINT32 v;
  OPJ_INT32 l_tx0, l_tx1, l_ty0, rq_nvec;
  OPJ_UINT32 l_dx_min, opaque;
  OPJ_UINT32 hdr;
  OPJ_UINT32 sign, notification, st, quantum_type;
  OPJ_UINT32 l_data_stride; /* pointers */
  opj_pi_iterator_t *p = 00;
  opj_tcp_t *l_tcp = 00;
  const opj_tccp_t *l_tccp = 00;
  opj_pi_comp_t *l_current_comp = 00;
  opj_image_comp_t *l_img_comp = 00;
  opj_pi_iterator_t *packet = 00;
  OPJ_UINT32 *l_encoding_value_ptr = 00; /* preconditions in debug */
  assert(00 != argc);
  assert(00 != p_image);
  assert(p_tile_no < argc->tw * argc->th); /* initializations */
  l_tcp = &argc->tcps[p_tile_no];
  hdr = l_tcp->numpocs + 1;
  l_data_stride = 4 * OPJ_J2K_MAXRLVLS;
  l_tmp_data = (OPJ_UINT32 *)opj_malloc(l_data_stride * p_image->numcomps *
                                        sizeof(OPJ_UINT32));
  if (!l_tmp_data) {
    return 00;
  }
  tiff = (OPJ_UINT32 **)opj_malloc(p_image->numcomps * sizeof(OPJ_UINT32 *));
  if (!tiff) {
    opj_free(l_tmp_data);
    return 00;
  } /* memory allocation for pi */
  p = opj_pi_create(p_image, argc, p_tile_no);
  if (!p) {
    opj_free(l_tmp_data);
    opj_free(tiff);
    return 00;
  }
  l_encoding_value_ptr = l_tmp_data; /* update pointer array */
  for (compno = 0; p_image->numcomps > compno; ++compno) {
    tiff[compno] = l_encoding_value_ptr;
    l_encoding_value_ptr += l_data_stride;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(p_image, argc, p_tile_no, &l_tx0, &l_tx1,
                                  &l_ty0, &rq_nvec, &l_dx_min, &opaque, &v,
                                  &ymax, tiff); /* step calculations */
  sign = 1;
  notification = v * sign;
  st = p_image->numcomps * notification;
  quantum_type = ymax * st; /* set values for first packet iterator */
  packet = p;               /* memory allocation for include */
  packet->include = (OPJ_INT16 *)opj_calloc(
      (l_tcp->numlayers + 1) * quantum_type, sizeof(OPJ_INT16));
  if (!packet->include) {
    opj_free(l_tmp_data);
    opj_free(tiff);
    opj_pi_destroy(p, hdr);
    return 00;
  } /* special treatment for the first packet iterator */
  l_current_comp = packet->comps;
  l_img_comp = p_image->comps;
  l_tccp = l_tcp->tccps;
  packet->tx0 = l_tx0;
  packet->ty0 = l_ty0;
  packet->tx1 = l_tx1;
  packet->ty1 = rq_nvec;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy
= l_img_comp->dy;*/
  packet->step_p = sign;
  packet->step_c = notification;
  packet->step_r = st;
  packet->step_l = quantum_type; /* allocation for components and number of
components has already been calculated by opj_pi_create */
  for (compno = 0; packet->numcomps > compno; ++compno) {
    opj_pi_resolution_t *l_res = l_current_comp->resolutions;
    l_encoding_value_ptr = tiff[compno];
    l_current_comp->dx = l_img_comp->dx;
    l_current_comp->dy =
        l_img_comp->dy; /* resolutions have already been initialized */
    pixels = 0;
    while (pixels < l_current_comp->numresolutions) {
      l_res->pdx = *(l_encoding_value_ptr++);
      l_res->pdy = *(l_encoding_value_ptr++);
      l_res->pw = *(l_encoding_value_ptr++);
      l_res->ph = *(l_encoding_value_ptr++);
      ++l_res;
      pixels++;
    }
    ++l_current_comp;
    ++l_img_comp;
    ++l_tccp;
  }
  ++packet;
  avpkt = 1;
  while (hdr > avpkt) {
    l_current_comp = packet->comps;
    l_img_comp = p_image->comps;
    l_tccp = l_tcp->tccps;
    packet->tx0 = l_tx0;
    packet->ty0 = l_ty0;
    packet->tx1 = l_tx1;
    packet->ty1 = rq_nvec;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    packet->step_p = sign;
    packet->step_c = notification;
    packet->step_r = st;
    packet->step_l = quantum_type; /* allocation for components and number of
components has already been calculated by opj_pi_create */
    for (compno = 0; compno < packet->numcomps; ++compno) {
      opj_pi_resolution_t *l_res = l_current_comp->resolutions;
      l_encoding_value_ptr = tiff[compno];
      l_current_comp->dx = l_img_comp->dx;
      l_current_comp->dy =
          l_img_comp->dy; /* resolutions have already been initialized */
      for (pixels = 0; pixels < l_current_comp->numresolutions; pixels++) {
        l_res->pdx = *(l_encoding_value_ptr++);
        l_res->pdy = *(l_encoding_value_ptr++);
        l_res->pw = *(l_encoding_value_ptr++);
        l_res->ph = *(l_encoding_value_ptr++);
        ++l_res;
      }
      ++l_current_comp;
      ++l_img_comp;
      ++l_tccp;
    } /* special treatment*/
    packet->include = (packet - 1)->include;
    ++packet;
    ++avpkt;
  }
  opj_free(l_tmp_data);
  l_tmp_data = 00;
  opj_free(tiff);
  tiff = 00;
  if (l_tcp->POC) {
    opj_pi_update_decode_poc(p, l_tcp, v, ymax);
  } else {
    opj_pi_update_decode_not_poc(p, l_tcp, v, ymax);
  }
  return p;
}