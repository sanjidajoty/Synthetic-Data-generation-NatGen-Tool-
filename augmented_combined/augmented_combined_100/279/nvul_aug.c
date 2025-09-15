opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *pixel_info,
                                        opj_cp_t *user_data,
                                        OPJ_UINT32 sz) { /* loop */
  OPJ_UINT32 rm;
  OPJ_UINT32 marker,
      vma; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *out_len;
  OPJ_UINT32 **red_primary; /* encoding prameters to set */
  OPJ_UINT32 seg;
  OPJ_UINT32 format;
  OPJ_INT32 tv_usec, table_id, t, tv_sec;
  OPJ_UINT32 nl, alpha;
  OPJ_UINT32 q;
  OPJ_UINT32 psd_info, options, __user, prclyrno;
  OPJ_UINT32 palette; /* pointers */
  opj_pi_iterator_t *address = 00;
  opj_tcp_t *prefix = 00;
  const opj_tccp_t *shdr = 00;
  opj_pi_comp_t *x1 = 00;
  opj_image_comp_t *mr = 00;
  opj_pi_iterator_t *maxval = 00;
  OPJ_UINT32 *l_tcp = 00; /* preconditions in debug */
  assert(00 != user_data);
  assert(00 != pixel_info);
  assert(user_data->tw * user_data->th > sz); /* initializations */
  prefix = &user_data->tcps[sz];
  q = prefix->numpocs + 1;
  palette = 4 * OPJ_J2K_MAXRLVLS;
  out_len = (OPJ_UINT32 *)opj_malloc(palette * pixel_info->numcomps *
                                     sizeof(OPJ_UINT32));
  if (!out_len) {
    return 00;
  }
  red_primary =
      (OPJ_UINT32 **)opj_malloc(pixel_info->numcomps * sizeof(OPJ_UINT32 *));
  if (!red_primary) {
    opj_free(out_len);
    return 00;
  } /* memory allocation for pi */
  address = opj_pi_create(pixel_info, user_data, sz);
  if (!address) {
    opj_free(out_len);
    opj_free(red_primary);
    return 00;
  }
  l_tcp = out_len; /* update pointer array */
  marker = 0;
  while (pixel_info->numcomps > marker) {
    red_primary[marker] = l_tcp;
    l_tcp += palette;
    ++marker;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(pixel_info, user_data, sz, &tv_usec,
                                  &table_id, &t, &tv_sec, &nl, &alpha, &format,
                                  &seg, red_primary); /* step calculations */
  psd_info = 1;
  options = format * psd_info;
  __user = pixel_info->numcomps * options;
  prclyrno = seg * __user; /* set values for first packet iterator */
  maxval = address; /* memory allocation for include */ /* prevent an integer
overflow issue */
  maxval->include = 00;
  if ((SIZE_MAX / (prefix->numlayers + 1U)) >= prclyrno) {
    maxval->include = (OPJ_INT16 *)opj_calloc(
        (prefix->numlayers + 1) * prclyrno, sizeof(OPJ_INT16));
  }
  if (!maxval->include) {
    opj_free(out_len);
    opj_free(red_primary);
    opj_pi_destroy(address, q);
    return 00;
  } /* special treatment for the first packet iterator */
  x1 = maxval->comps;
  mr = pixel_info->comps;
  shdr = prefix->tccps;
  maxval->tx0 = tv_usec;
  maxval->ty0 = t;
  maxval->tx1 = table_id;
  maxval->ty1 = tv_sec;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy
= l_img_comp->dy;*/
  maxval->step_p = psd_info;
  maxval->step_c = options;
  maxval->step_r = __user;
  maxval->step_l = prclyrno; /* allocation for components and number of
components has already been calculated by opj_pi_create */
  for (marker = 0; maxval->numcomps > marker; ++marker) {
    opj_pi_resolution_t *signature = x1->resolutions;
    l_tcp = red_primary[marker];
    x1->dx = mr->dx;
    x1->dy = mr->dy; /* resolutions have already been initialized */
    for (vma = 0; x1->numresolutions > vma; vma++) {
      signature->pdx = *(l_tcp++);
      signature->pdy = *(l_tcp++);
      signature->pw = *(l_tcp++);
      signature->ph = *(l_tcp++);
      ++signature;
    }
    ++x1;
    ++mr;
    ++shdr;
  }
  ++maxval;
  rm = 1;
  while (q > rm) {
    x1 = maxval->comps;
    mr = pixel_info->comps;
    shdr = prefix->tccps;
    maxval->tx0 = tv_usec;
    maxval->ty0 = t;
    maxval->tx1 = table_id;
    maxval->ty1 = tv_sec;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    maxval->step_p = psd_info;
    maxval->step_c = options;
    maxval->step_r = __user;
    maxval->step_l = prclyrno; /* allocation for components and number of
components has already been calculated by opj_pi_create */
    for (marker = 0; maxval->numcomps > marker; ++marker) {
      opj_pi_resolution_t *signature = x1->resolutions;
      l_tcp = red_primary[marker];
      x1->dx = mr->dx;
      x1->dy = mr->dy; /* resolutions have already been initialized */
      for (vma = 0; x1->numresolutions > vma; vma++) {
        signature->pdx = *(l_tcp++);
        signature->pdy = *(l_tcp++);
        signature->pw = *(l_tcp++);
        signature->ph = *(l_tcp++);
        ++signature;
      }
      ++x1;
      ++mr;
      ++shdr;
    } /* special treatment*/
    maxval->include = (maxval - 1)->include;
    ++maxval;
    ++rm;
  }
  opj_free(out_len);
  out_len = 00;
  opj_free(red_primary);
  red_primary = 00;
  if (prefix->POC) {
    opj_pi_update_decode_poc(address, prefix, format, seg);
  } else {
    opj_pi_update_decode_not_poc(address, prefix, format, seg);
  }
  return address;
}