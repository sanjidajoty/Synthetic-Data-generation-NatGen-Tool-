opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *str, opj_cp_t *config,
                                        OPJ_UINT32 si) { /* loop */
  OPJ_UINT32 alpha;
  OPJ_UINT32 offset, str_type; /* to store w, h, dx and dy fro all components
and resolutions */
  OPJ_UINT32 *hdr;
  OPJ_UINT32 **tv_sec; /* encoding prameters to set */
  OPJ_UINT32 num;
  OPJ_UINT32 stream;
  OPJ_INT32 nb_sections, compno, tv, height;
  OPJ_UINT32 prog, tag_value;
  OPJ_UINT32 oldval;
  OPJ_UINT32 old, ns, rq_nvec, data;
  OPJ_UINT32 number_pixels; /* pointers */
  opj_pi_iterator_t *pages = 00;
  opj_tcp_t *second = 00;
  const opj_tccp_t *verbose = 00;
  opj_pi_comp_t *rs = 00;
  opj_image_comp_t *sample_size = 00;
  opj_pi_iterator_t *gb = 00;
  OPJ_UINT32 *endp = 00; /* preconditions in debug */
  assert(00 != config);
  assert(00 != str);
  assert(config->tw * config->th > si); /* initializations */
  second = &config->tcps[si];
  oldval = second->numpocs + 1;
  number_pixels = 4 * OPJ_J2K_MAXRLVLS;
  hdr = (OPJ_UINT32 *)opj_malloc(number_pixels * str->numcomps *
                                 sizeof(OPJ_UINT32));
  if (!hdr) {
    return 00;
  }
  tv_sec = (OPJ_UINT32 **)opj_malloc(str->numcomps * sizeof(OPJ_UINT32 *));
  if (!tv_sec) {
    opj_free(hdr);
    return 00;
  } /* memory allocation for pi */
  pages = opj_pi_create(str, config, si);
  if (!pages) {
    opj_free(hdr);
    opj_free(tv_sec);
    return 00;
  }
  endp = hdr; /* update pointer array */
  for (offset = 0; str->numcomps > offset; ++offset) {
    tv_sec[offset] = endp;
    endp += number_pixels;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(str, config, si, &nb_sections, &compno, &tv,
                                  &height, &prog, &tag_value, &stream, &num,
                                  tv_sec); /* step calculations */
  old = 1;
  ns = stream * old;
  rq_nvec = str->numcomps * ns;
  data = num * rq_nvec; /* set values for first packet iterator */
  gb = pages;           /* memory allocation for include */
  gb->include = (OPJ_INT16 *)opj_calloc((second->numlayers + 1) * data,
                                        sizeof(OPJ_INT16));
  if (!gb->include) {
    opj_free(hdr);
    opj_free(tv_sec);
    opj_pi_destroy(pages, oldval);
    return 00;
  } /* special treatment for the first packet iterator */
  rs = gb->comps;
  sample_size = str->comps;
  verbose = second->tccps;
  gb->tx0 = nb_sections;
  gb->ty0 = tv;
  gb->tx1 = compno;
  gb->ty1 = height; /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy =
l_img_comp->dy;*/
  gb->step_p = old;
  gb->step_c = ns;
  gb->step_r = rq_nvec;
  gb->step_l = data; /* allocation for components and number of components has
already been calculated by opj_pi_create */
  for (offset = 0; gb->numcomps > offset; ++offset) {
    opj_pi_resolution_t *link_section_name = rs->resolutions;
    endp = tv_sec[offset];
    rs->dx = sample_size->dx;
    rs->dy = sample_size->dy; /* resolutions have already been initialized */
    str_type = 0;
    while (rs->numresolutions > str_type) {
      link_section_name->pdx = *(endp++);
      link_section_name->pdy = *(endp++);
      link_section_name->pw = *(endp++);
      link_section_name->ph = *(endp++);
      ++link_section_name;
      str_type++;
    }
    ++rs;
    ++sample_size;
    ++verbose;
  }
  ++gb;
  alpha = 1;
  while (oldval > alpha) {
    rs = gb->comps;
    sample_size = str->comps;
    verbose = second->tccps;
    gb->tx0 = nb_sections;
    gb->ty0 = tv;
    gb->tx1 = compno;
    gb->ty1 = height;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    gb->step_p = old;
    gb->step_c = ns;
    gb->step_r = rq_nvec;
    gb->step_l = data; /* allocation for components and number of components has
already been calculated by opj_pi_create */
    for (offset = 0; gb->numcomps > offset; ++offset) {
      opj_pi_resolution_t *link_section_name = rs->resolutions;
      endp = tv_sec[offset];
      rs->dx = sample_size->dx;
      rs->dy = sample_size->dy; /* resolutions have already been initialized */
      for (str_type = 0; rs->numresolutions > str_type; str_type++) {
        link_section_name->pdx = *(endp++);
        link_section_name->pdy = *(endp++);
        link_section_name->pw = *(endp++);
        link_section_name->ph = *(endp++);
        ++link_section_name;
      }
      ++rs;
      ++sample_size;
      ++verbose;
    } /* special treatment*/
    gb->include = (gb - 1)->include;
    ++gb;
    ++alpha;
  }
  opj_free(hdr);
  hdr = 00;
  opj_free(tv_sec);
  tv_sec = 00;
  if (second->POC) {
    opj_pi_update_decode_poc(pages, second, stream, num);
  } else {
    opj_pi_update_decode_not_poc(pages, second, stream, num);
  }
  return pages;
}