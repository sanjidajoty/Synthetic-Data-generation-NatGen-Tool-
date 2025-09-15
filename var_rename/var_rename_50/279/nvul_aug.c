opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *p_image, opj_cp_t *rsp_iov,
                                        OPJ_UINT32 depth) { /* loop */
  OPJ_UINT32 pino;
  OPJ_UINT32 substrs,
      resno; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *l_tmp_data;
  OPJ_UINT32 **l_tmp_ptr; /* encoding prameters to set */
  OPJ_UINT32 property;
  OPJ_UINT32 sockfd;
  OPJ_INT32 base, buffer, l_ty0, l_ty1;
  OPJ_UINT32 rpy, l_dy_min;
  OPJ_UINT32 green_primary;
  OPJ_UINT32 l_step_p, vda_name, l_step_r, exception;
  OPJ_UINT32 res; /* pointers */
  opj_pi_iterator_t *owner = 00;
  opj_tcp_t *ch = 00;
  const opj_tccp_t *l_tccp = 00;
  opj_pi_comp_t *l_current_comp = 00;
  opj_image_comp_t *l_img_comp = 00;
  opj_pi_iterator_t *l_current_pi = 00;
  OPJ_UINT32 *l_encoding_value_ptr = 00; /* preconditions in debug */
  assert(rsp_iov != 00);
  assert(p_image != 00);
  assert(depth < rsp_iov->tw * rsp_iov->th); /* initializations */
  ch = &rsp_iov->tcps[depth];
  green_primary = ch->numpocs + 1;
  res = 4 * OPJ_J2K_MAXRLVLS;
  l_tmp_data =
      (OPJ_UINT32 *)opj_malloc(res * p_image->numcomps * sizeof(OPJ_UINT32));
  if (!l_tmp_data) {
    return 00;
  }
  l_tmp_ptr =
      (OPJ_UINT32 **)opj_malloc(p_image->numcomps * sizeof(OPJ_UINT32 *));
  if (!l_tmp_ptr) {
    opj_free(l_tmp_data);
    return 00;
  } /* memory allocation for pi */
  owner = opj_pi_create(p_image, rsp_iov, depth);
  if (!owner) {
    opj_free(l_tmp_data);
    opj_free(l_tmp_ptr);
    return 00;
  }
  l_encoding_value_ptr = l_tmp_data; /* update pointer array */
  for (substrs = 0; substrs < p_image->numcomps; ++substrs) {
    l_tmp_ptr[substrs] = l_encoding_value_ptr;
    l_encoding_value_ptr += res;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(p_image, rsp_iov, depth, &base, &buffer,
                                  &l_ty0, &l_ty1, &rpy, &l_dy_min, &sockfd,
                                  &property, l_tmp_ptr); /* step calculations */
  l_step_p = 1;
  vda_name = sockfd * l_step_p;
  l_step_r = p_image->numcomps * vda_name;
  exception = property * l_step_r; /* set values for first packet iterator */
  l_current_pi = owner;
      /* memory allocation for include */ /* prevent an integer overflow issue
                                           */
  l_current_pi->include = 00;
  if (exception <= (SIZE_MAX / (ch->numlayers + 1U))) {
    l_current_pi->include = (OPJ_INT16 *)opj_calloc(
        (ch->numlayers + 1) * exception, sizeof(OPJ_INT16));
  }
  if (!l_current_pi->include) {
    opj_free(l_tmp_data);
    opj_free(l_tmp_ptr);
    opj_pi_destroy(owner, green_primary);
    return 00;
  } /* special treatment for the first packet iterator */
  l_current_comp = l_current_pi->comps;
  l_img_comp = p_image->comps;
  l_tccp = ch->tccps;
  l_current_pi->tx0 = base;
  l_current_pi->ty0 = l_ty0;
  l_current_pi->tx1 = buffer;
  l_current_pi->ty1 = l_ty1;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy =
                                                l_img_comp->dy;*/
  l_current_pi->step_p = l_step_p;
  l_current_pi->step_c = vda_name;
  l_current_pi->step_r = l_step_r;
  l_current_pi->step_l =
      exception; /* allocation for components and number of components has
                    already been calculated by opj_pi_create */
  for (substrs = 0; substrs < l_current_pi->numcomps; ++substrs) {
    opj_pi_resolution_t *pkt = l_current_comp->resolutions;
    l_encoding_value_ptr = l_tmp_ptr[substrs];
    l_current_comp->dx = l_img_comp->dx;
    l_current_comp->dy =
        l_img_comp->dy; /* resolutions have already been initialized */
    for (resno = 0; resno < l_current_comp->numresolutions; resno++) {
      pkt->pdx = *(l_encoding_value_ptr++);
      pkt->pdy = *(l_encoding_value_ptr++);
      pkt->pw = *(l_encoding_value_ptr++);
      pkt->ph = *(l_encoding_value_ptr++);
      ++pkt;
    }
    ++l_current_comp;
    ++l_img_comp;
    ++l_tccp;
  }
  ++l_current_pi;
  for (pino = 1; pino < green_primary; ++pino) {
    l_current_comp = l_current_pi->comps;
    l_img_comp = p_image->comps;
    l_tccp = ch->tccps;
    l_current_pi->tx0 = base;
    l_current_pi->ty0 = l_ty0;
    l_current_pi->tx1 = buffer;
    l_current_pi->ty1 = l_ty1;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    l_current_pi->step_p = l_step_p;
    l_current_pi->step_c = vda_name;
    l_current_pi->step_r = l_step_r;
    l_current_pi->step_l =
        exception; /* allocation for components and number of components has
                      already been calculated by opj_pi_create */
    for (substrs = 0; substrs < l_current_pi->numcomps; ++substrs) {
      opj_pi_resolution_t *pkt = l_current_comp->resolutions;
      l_encoding_value_ptr = l_tmp_ptr[substrs];
      l_current_comp->dx = l_img_comp->dx;
      l_current_comp->dy =
          l_img_comp->dy; /* resolutions have already been initialized */
      for (resno = 0; resno < l_current_comp->numresolutions; resno++) {
        pkt->pdx = *(l_encoding_value_ptr++);
        pkt->pdy = *(l_encoding_value_ptr++);
        pkt->pw = *(l_encoding_value_ptr++);
        pkt->ph = *(l_encoding_value_ptr++);
        ++pkt;
      }
      ++l_current_comp;
      ++l_img_comp;
      ++l_tccp;
    } /* special treatment*/
    l_current_pi->include = (l_current_pi - 1)->include;
    ++l_current_pi;
  }
  opj_free(l_tmp_data);
  l_tmp_data = 00;
  opj_free(l_tmp_ptr);
  l_tmp_ptr = 00;
  if (ch->POC) {
    opj_pi_update_decode_poc(owner, ch, sockfd, property);
  } else {
    opj_pi_update_decode_not_poc(owner, ch, sockfd, property);
  }
  return owner;
}