opj_pi_iterator_t *
opj_pi_create_decode(opj_image_t *scale, opj_cp_t *message,
                     OPJ_UINT32 samples_per_pixel) { /* loop */
  OPJ_UINT32 offset;
  OPJ_UINT32 depth,
      anal; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *size_t;
  OPJ_UINT32 **success; /* encoding prameters to set */
  OPJ_UINT32 profile;
  OPJ_UINT32 width;
  OPJ_INT32 mean, mm, t, max_value;
  OPJ_UINT32 user, sg;
  OPJ_UINT32 m;
  OPJ_UINT32 scene, ldblk, blue, value;
  OPJ_UINT32 maxval; /* pointers */
  opj_pi_iterator_t *buf_len = 00;
  opj_tcp_t *rec = 00;
  const opj_tccp_t *progress = 00;
  opj_pi_comp_t *isum = 00;
  opj_image_comp_t *count = 00;
  opj_pi_iterator_t *output = 00;
  OPJ_UINT32 *sz = 00; /* preconditions in debug */
  assert(message != 00);
  assert(scale != 00);
  assert(samples_per_pixel < message->tw * message->th); /* initializations */
  rec = &message->tcps[samples_per_pixel];
  m = rec->numpocs + 1;
  maxval = 4 * OPJ_J2K_MAXRLVLS;
  size_t =
      (OPJ_UINT32 *)opj_malloc(maxval * scale->numcomps * sizeof(OPJ_UINT32));
  if (!size_t) {
    return 00;
  }
  success = (OPJ_UINT32 **)opj_malloc(scale->numcomps * sizeof(OPJ_UINT32 *));
  if (!success) {
    opj_free(size_t);
    return 00;
  } /* memory allocation for pi */
  buf_len = opj_pi_create(scale, message, samples_per_pixel);
  if (!buf_len) {
    opj_free(size_t);
    opj_free(success);
    return 00;
  }
  sz = size_t; /* update pointer array */
  for (depth = 0; depth < scale->numcomps; ++depth) {
    success[depth] = sz;
    sz += maxval;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(scale, message, samples_per_pixel, &mean, &mm,
                                  &t, &max_value, &user, &sg, &width, &profile,
                                  success); /* step calculations */
  scene = 1;
  ldblk = width * scene;
  blue = scale->numcomps * ldblk;
  value = profile * blue; /* set values for first packet iterator */
  output = buf_len; /* memory allocation for include */ /* prevent an integer
                                                           overflow issue */
  output->include = 00;
  if (value <= (SIZE_MAX / (rec->numlayers + 1U))) {
    output->include = (OPJ_INT16 *)opj_calloc((rec->numlayers + 1) * value,
                                              sizeof(OPJ_INT16));
  }
  if (!output->include) {
    opj_free(size_t);
    opj_free(success);
    opj_pi_destroy(buf_len, m);
    return 00;
  } /* special treatment for the first packet iterator */
  isum = output->comps;
  count = scale->comps;
  progress = rec->tccps;
  output->tx0 = mean;
  output->ty0 = t;
  output->tx1 = mm;
  output->ty1 = max_value;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy =
                                                l_img_comp->dy;*/
  output->step_p = scene;
  output->step_c = ldblk;
  output->step_r = blue;
  output->step_l = value; /* allocation for components and number of components
                             has already been calculated by opj_pi_create */
  for (depth = 0; depth < output->numcomps; ++depth) {
    opj_pi_resolution_t *unique_file = isum->resolutions;
    sz = success[depth];
    isum->dx = count->dx;
    isum->dy = count->dy; /* resolutions have already been initialized */
    for (anal = 0; anal < isum->numresolutions; anal++) {
      unique_file->pdx = *(sz++);
      unique_file->pdy = *(sz++);
      unique_file->pw = *(sz++);
      unique_file->ph = *(sz++);
      ++unique_file;
    }
    ++isum;
    ++count;
    ++progress;
  }
  ++output;
  for (offset = 1; offset < m; ++offset) {
    isum = output->comps;
    count = scale->comps;
    progress = rec->tccps;
    output->tx0 = mean;
    output->ty0 = t;
    output->tx1 = mm;
    output->ty1 = max_value;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    output->step_p = scene;
    output->step_c = ldblk;
    output->step_r = blue;
    output->step_l =
        value; /* allocation for components and number of components has already
                  been calculated by opj_pi_create */
    for (depth = 0; depth < output->numcomps; ++depth) {
      opj_pi_resolution_t *unique_file = isum->resolutions;
      sz = success[depth];
      isum->dx = count->dx;
      isum->dy = count->dy; /* resolutions have already been initialized */
      for (anal = 0; anal < isum->numresolutions; anal++) {
        unique_file->pdx = *(sz++);
        unique_file->pdy = *(sz++);
        unique_file->pw = *(sz++);
        unique_file->ph = *(sz++);
        ++unique_file;
      }
      ++isum;
      ++count;
      ++progress;
    } /* special treatment*/
    output->include = (output - 1)->include;
    ++output;
  }
  opj_free(size_t);
  size_t = 00;
  opj_free(success);
  success = 00;
  if (rec->POC) {
    opj_pi_update_decode_poc(buf_len, rec, width, profile);
  } else {
    opj_pi_update_decode_not_poc(buf_len, rec, width, profile);
  }
  return buf_len;
}