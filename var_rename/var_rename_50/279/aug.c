opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *p_image, opj_cp_t *p_cp,
                                        OPJ_UINT32 y0) { /* loop */
  OPJ_UINT32 errno;
  OPJ_UINT32 compno,
      gamma; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *endian;
  OPJ_UINT32 **one; /* encoding prameters to set */
  OPJ_UINT32 shift;
  OPJ_UINT32 sg;
  OPJ_INT32 l_tx0, l_tx1, l_ty0, proc;
  OPJ_UINT32 l_dx_min, uid;
  OPJ_UINT32 l_bound;
  OPJ_UINT32 threshold_image, link_section_name, t, l_step_l;
  OPJ_UINT32 l_data_stride; /* pointers */
  opj_pi_iterator_t *l_pi = 00;
  opj_tcp_t *diff = 00;
  const opj_tccp_t *l_tccp = 00;
  opj_pi_comp_t *host_call = 00;
  opj_image_comp_t *length = 00;
  opj_pi_iterator_t *l_current_pi = 00;
  OPJ_UINT32 *l_encoding_value_ptr = 00; /* preconditions in debug */
  assert(p_cp != 00);
  assert(p_image != 00);
  assert(y0 < p_cp->tw * p_cp->th); /* initializations */
  diff = &p_cp->tcps[y0];
  l_bound = diff->numpocs + 1;
  l_data_stride = 4 * OPJ_J2K_MAXRLVLS;
  endian = (OPJ_UINT32 *)opj_malloc(l_data_stride * p_image->numcomps *
                                    sizeof(OPJ_UINT32));
  if (!endian) {
    return 00;
  }
  one = (OPJ_UINT32 **)opj_malloc(p_image->numcomps * sizeof(OPJ_UINT32 *));
  if (!one) {
    opj_free(endian);
    return 00;
  } /* memory allocation for pi */
  l_pi = opj_pi_create(p_image, p_cp, y0);
  if (!l_pi) {
    opj_free(endian);
    opj_free(one);
    return 00;
  }
  l_encoding_value_ptr = endian; /* update pointer array */
  for (compno = 0; compno < p_image->numcomps; ++compno) {
    one[compno] = l_encoding_value_ptr;
    l_encoding_value_ptr += l_data_stride;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(p_image, p_cp, y0, &l_tx0, &l_tx1, &l_ty0,
                                  &proc, &l_dx_min, &uid, &sg, &shift,
                                  one); /* step calculations */
  threshold_image = 1;
  link_section_name = sg * threshold_image;
  t = p_image->numcomps * link_section_name;
  l_step_l = shift * t; /* set values for first packet iterator */
  l_current_pi = l_pi;  /* memory allocation for include */
  l_current_pi->include = (OPJ_INT16 *)opj_calloc(
      (diff->numlayers + 1) * l_step_l, sizeof(OPJ_INT16));
  if (!l_current_pi->include) {
    opj_free(endian);
    opj_free(one);
    opj_pi_destroy(l_pi, l_bound);
    return 00;
  } /* special treatment for the first packet iterator */
  host_call = l_current_pi->comps;
  length = p_image->comps;
  l_tccp = diff->tccps;
  l_current_pi->tx0 = l_tx0;
  l_current_pi->ty0 = l_ty0;
  l_current_pi->tx1 = l_tx1;
  l_current_pi->ty1 = proc;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy =
                                                l_img_comp->dy;*/
  l_current_pi->step_p = threshold_image;
  l_current_pi->step_c = link_section_name;
  l_current_pi->step_r = t;
  l_current_pi->step_l =
      l_step_l; /* allocation for components and number of components has
                   already been calculated by opj_pi_create */
  for (compno = 0; compno < l_current_pi->numcomps; ++compno) {
    opj_pi_resolution_t *l_res = host_call->resolutions;
    l_encoding_value_ptr = one[compno];
    host_call->dx = length->dx;
    host_call->dy = length->dy; /* resolutions have already been initialized */
    for (gamma = 0; gamma < host_call->numresolutions; gamma++) {
      l_res->pdx = *(l_encoding_value_ptr++);
      l_res->pdy = *(l_encoding_value_ptr++);
      l_res->pw = *(l_encoding_value_ptr++);
      l_res->ph = *(l_encoding_value_ptr++);
      ++l_res;
    }
    ++host_call;
    ++length;
    ++l_tccp;
  }
  ++l_current_pi;
  for (errno = 1; errno < l_bound; ++errno) {
    host_call = l_current_pi->comps;
    length = p_image->comps;
    l_tccp = diff->tccps;
    l_current_pi->tx0 = l_tx0;
    l_current_pi->ty0 = l_ty0;
    l_current_pi->tx1 = l_tx1;
    l_current_pi->ty1 = proc;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    l_current_pi->step_p = threshold_image;
    l_current_pi->step_c = link_section_name;
    l_current_pi->step_r = t;
    l_current_pi->step_l =
        l_step_l; /* allocation for components and number of components has
                     already been calculated by opj_pi_create */
    for (compno = 0; compno < l_current_pi->numcomps; ++compno) {
      opj_pi_resolution_t *l_res = host_call->resolutions;
      l_encoding_value_ptr = one[compno];
      host_call->dx = length->dx;
      host_call->dy =
          length->dy; /* resolutions have already been initialized */
      for (gamma = 0; gamma < host_call->numresolutions; gamma++) {
        l_res->pdx = *(l_encoding_value_ptr++);
        l_res->pdy = *(l_encoding_value_ptr++);
        l_res->pw = *(l_encoding_value_ptr++);
        l_res->ph = *(l_encoding_value_ptr++);
        ++l_res;
      }
      ++host_call;
      ++length;
      ++l_tccp;
    } /* special treatment*/
    l_current_pi->include = (l_current_pi - 1)->include;
    ++l_current_pi;
  }
  opj_free(endian);
  endian = 00;
  opj_free(one);
  one = 00;
  if (diff->POC) {
    opj_pi_update_decode_poc(l_pi, diff, sg, shift);
  } else {
    opj_pi_update_decode_not_poc(l_pi, diff, sg, shift);
  }
  return l_pi;
}