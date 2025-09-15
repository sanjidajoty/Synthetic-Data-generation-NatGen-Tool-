opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *p_image, opj_cp_t *p_cp,
                                        OPJ_UINT32 p_tile_no) { /* loop */
  OPJ_UINT32 pino;
  OPJ_UINT32 csum,
      nbytes; /* to store w, h, dx and dy fro all components and resolutions */
  OPJ_UINT32 *l_tmp_data;
  OPJ_UINT32 **l_tmp_ptr; /* encoding prameters to set */
  OPJ_UINT32 rsp;
  OPJ_UINT32 clone_info;
  OPJ_INT32 l_tx0, bits, noff, l_ty1;
  OPJ_UINT32 l_dx_min, o;
  OPJ_UINT32 l_bound;
  OPJ_UINT32 l_step_p, l_step_c, l_step_r, image2;
  OPJ_UINT32 file_size; /* pointers */
  opj_pi_iterator_t *image_info = 00;
  opj_tcp_t *l_tcp = 00;
  const opj_tccp_t *rq_iov = 00;
  opj_pi_comp_t *z = 00;
  opj_image_comp_t *s_addr = 00;
  opj_pi_iterator_t *unique_file = 00;
  OPJ_UINT32 *indexes = 00; /* preconditions in debug */
  assert(00 != p_cp);
  assert(p_image != 00);
  assert(p_tile_no < p_cp->tw * p_cp->th); /* initializations */
  l_tcp = &p_cp->tcps[p_tile_no];
  l_bound = l_tcp->numpocs + 1;
  file_size = 4 * OPJ_J2K_MAXRLVLS;
  l_tmp_data = (OPJ_UINT32 *)opj_malloc(file_size * p_image->numcomps *
                                        sizeof(OPJ_UINT32));
  if (!l_tmp_data) {
    return 00;
  }
  l_tmp_ptr =
      (OPJ_UINT32 **)opj_malloc(p_image->numcomps * sizeof(OPJ_UINT32 *));
  if (!l_tmp_ptr) {
    opj_free(l_tmp_data);
    return 00;
  } /* memory allocation for pi */
  image_info = opj_pi_create(p_image, p_cp, p_tile_no);
  if (!image_info) {
    opj_free(l_tmp_data);
    opj_free(l_tmp_ptr);
    return 00;
  }
  indexes = l_tmp_data; /* update pointer array */
  csum = 0;
  while (p_image->numcomps > csum) {
    l_tmp_ptr[csum] = indexes;
    indexes += file_size;
    ++csum;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(p_image, p_cp, p_tile_no, &l_tx0, &bits,
                                  &noff, &l_ty1, &l_dx_min, &o, &clone_info,
                                  &rsp, l_tmp_ptr); /* step calculations */
  l_step_p = 1;
  l_step_c = clone_info * l_step_p;
  l_step_r = p_image->numcomps * l_step_c;
  image2 = rsp * l_step_r; /* set values for first packet iterator */
  unique_file = image_info; /* memory allocation for include */ /* prevent an
integer overflow issue */
  unique_file->include = 00;
  if ((SIZE_MAX / (l_tcp->numlayers + 1U)) >= image2) {
    unique_file->include = (OPJ_INT16 *)opj_calloc(
        (l_tcp->numlayers + 1) * image2, sizeof(OPJ_INT16));
  }
  if (!unique_file->include) {
    opj_free(l_tmp_data);
    opj_free(l_tmp_ptr);
    opj_pi_destroy(image_info, l_bound);
    return 00;
  } /* special treatment for the first packet iterator */
  z = unique_file->comps;
  s_addr = p_image->comps;
  rq_iov = l_tcp->tccps;
  unique_file->tx0 = l_tx0;
  unique_file->ty0 = noff;
  unique_file->tx1 = bits;
  unique_file->ty1 = l_ty1;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy
= l_img_comp->dy;*/
  unique_file->step_p = l_step_p;
  unique_file->step_c = l_step_c;
  unique_file->step_r = l_step_r;
  unique_file->step_l = image2; /* allocation for components and number of
components has already been calculated by opj_pi_create */
  for (csum = 0; unique_file->numcomps > csum; ++csum) {
    opj_pi_resolution_t *l_res = z->resolutions;
    indexes = l_tmp_ptr[csum];
    z->dx = s_addr->dx;
    z->dy = s_addr->dy; /* resolutions have already been initialized */
    for (nbytes = 0; nbytes < z->numresolutions; nbytes++) {
      l_res->pdx = *(indexes++);
      l_res->pdy = *(indexes++);
      l_res->pw = *(indexes++);
      l_res->ph = *(indexes++);
      ++l_res;
    }
    ++z;
    ++s_addr;
    ++rq_iov;
  }
  ++unique_file;
  pino = 1;
  while (l_bound > pino) {
    z = unique_file->comps;
    s_addr = p_image->comps;
    rq_iov = l_tcp->tccps;
    unique_file->tx0 = l_tx0;
    unique_file->ty0 = noff;
    unique_file->tx1 = bits;
    unique_file->ty1 = l_ty1;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    unique_file->step_p = l_step_p;
    unique_file->step_c = l_step_c;
    unique_file->step_r = l_step_r;
    unique_file->step_l = image2; /* allocation for components and number of
components has already been calculated by opj_pi_create */
    for (csum = 0; csum < unique_file->numcomps; ++csum) {
      opj_pi_resolution_t *l_res = z->resolutions;
      indexes = l_tmp_ptr[csum];
      z->dx = s_addr->dx;
      z->dy = s_addr->dy; /* resolutions have already been initialized */
      for (nbytes = 0; nbytes < z->numresolutions; nbytes++) {
        l_res->pdx = *(indexes++);
        l_res->pdy = *(indexes++);
        l_res->pw = *(indexes++);
        l_res->ph = *(indexes++);
        ++l_res;
      }
      ++z;
      ++s_addr;
      ++rq_iov;
    } /* special treatment*/
    unique_file->include = (unique_file - 1)->include;
    ++unique_file;
    ++pino;
  }
  opj_free(l_tmp_data);
  l_tmp_data = 00;
  opj_free(l_tmp_ptr);
  l_tmp_ptr = 00;
  if (l_tcp->POC) {
    opj_pi_update_decode_poc(image_info, l_tcp, clone_info, rsp);
  } else {
    opj_pi_update_decode_not_poc(image_info, l_tcp, clone_info, rsp);
  }
  return image_info;
}