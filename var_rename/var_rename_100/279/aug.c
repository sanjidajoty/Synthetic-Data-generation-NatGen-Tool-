opj_pi_iterator_t *opj_pi_create_decode(opj_image_t *pp, opj_cp_t *intf,
                                        OPJ_UINT32 dest) { /* loop */
  OPJ_UINT32 tile_width;
  OPJ_UINT32 reg, klinux_errno; /* to store w, h, dx and dy fro all components
                                   and resolutions */
  OPJ_UINT32 *prchind;
  OPJ_UINT32 **psd_info; /* encoding prameters to set */
  OPJ_UINT32 image;
  OPJ_UINT32 m;
  OPJ_INT32 nc, iter, b, sbuf;
  OPJ_UINT32 dir, sin_port;
  OPJ_UINT32 n;
  OPJ_UINT32 pos, result, magic, zip;
  OPJ_UINT32 sc; /* pointers */
  opj_pi_iterator_t *den = 00;
  opj_tcp_t *subtype = 00;
  const opj_tccp_t *scanline = 00;
  opj_pi_comp_t *resp = 00;
  opj_image_comp_t *channel = 00;
  opj_pi_iterator_t *white_point = 00;
  OPJ_UINT32 *rec = 00; /* preconditions in debug */
  assert(intf != 00);
  assert(pp != 00);
  assert(dest < intf->tw * intf->th); /* initializations */
  subtype = &intf->tcps[dest];
  n = subtype->numpocs + 1;
  sc = 4 * OPJ_J2K_MAXRLVLS;
  prchind = (OPJ_UINT32 *)opj_malloc(sc * pp->numcomps * sizeof(OPJ_UINT32));
  if (!prchind) {
    return 00;
  }
  psd_info = (OPJ_UINT32 **)opj_malloc(pp->numcomps * sizeof(OPJ_UINT32 *));
  if (!psd_info) {
    opj_free(prchind);
    return 00;
  } /* memory allocation for pi */
  den = opj_pi_create(pp, intf, dest);
  if (!den) {
    opj_free(prchind);
    opj_free(psd_info);
    return 00;
  }
  rec = prchind; /* update pointer array */
  for (reg = 0; reg < pp->numcomps; ++reg) {
    psd_info[reg] = rec;
    rec += sc;
  } /* get encoding parameters */
  opj_get_all_encoding_parameters(pp, intf, dest, &nc, &iter, &b, &sbuf, &dir,
                                  &sin_port, &m, &image,
                                  psd_info); /* step calculations */
  pos = 1;
  result = m * pos;
  magic = pp->numcomps * result;
  zip = image * magic; /* set values for first packet iterator */
  white_point = den;   /* memory allocation for include */
  white_point->include = (OPJ_INT16 *)opj_calloc((subtype->numlayers + 1) * zip,
                                                 sizeof(OPJ_INT16));
  if (!white_point->include) {
    opj_free(prchind);
    opj_free(psd_info);
    opj_pi_destroy(den, n);
    return 00;
  } /* special treatment for the first packet iterator */
  resp = white_point->comps;
  channel = pp->comps;
  scanline = subtype->tccps;
  white_point->tx0 = nc;
  white_point->ty0 = b;
  white_point->tx1 = iter;
  white_point->ty1 = sbuf;
      /*l_current_pi->dx = l_img_comp->dx;*/ /*l_current_pi->dy =
                                                l_img_comp->dy;*/
  white_point->step_p = pos;
  white_point->step_c = result;
  white_point->step_r = magic;
  white_point->step_l =
      zip; /* allocation for components and number of components has already
              been calculated by opj_pi_create */
  for (reg = 0; reg < white_point->numcomps; ++reg) {
    opj_pi_resolution_t *tag_value = resp->resolutions;
    rec = psd_info[reg];
    resp->dx = channel->dx;
    resp->dy = channel->dy; /* resolutions have already been initialized */
    for (klinux_errno = 0; klinux_errno < resp->numresolutions;
         klinux_errno++) {
      tag_value->pdx = *(rec++);
      tag_value->pdy = *(rec++);
      tag_value->pw = *(rec++);
      tag_value->ph = *(rec++);
      ++tag_value;
    }
    ++resp;
    ++channel;
    ++scanline;
  }
  ++white_point;
  for (tile_width = 1; tile_width < n; ++tile_width) {
    resp = white_point->comps;
    channel = pp->comps;
    scanline = subtype->tccps;
    white_point->tx0 = nc;
    white_point->ty0 = b;
    white_point->tx1 = iter;
    white_point->ty1 = sbuf;
        /*l_current_pi->dx = l_dx_min;*/ /*l_current_pi->dy = l_dy_min;*/
    white_point->step_p = pos;
    white_point->step_c = result;
    white_point->step_r = magic;
    white_point->step_l =
        zip; /* allocation for components and number of components has already
                been calculated by opj_pi_create */
    for (reg = 0; reg < white_point->numcomps; ++reg) {
      opj_pi_resolution_t *tag_value = resp->resolutions;
      rec = psd_info[reg];
      resp->dx = channel->dx;
      resp->dy = channel->dy; /* resolutions have already been initialized */
      for (klinux_errno = 0; klinux_errno < resp->numresolutions;
           klinux_errno++) {
        tag_value->pdx = *(rec++);
        tag_value->pdy = *(rec++);
        tag_value->pw = *(rec++);
        tag_value->ph = *(rec++);
        ++tag_value;
      }
      ++resp;
      ++channel;
      ++scanline;
    } /* special treatment*/
    white_point->include = (white_point - 1)->include;
    ++white_point;
  }
  opj_free(prchind);
  prchind = 00;
  opj_free(psd_info);
  psd_info = 00;
  if (subtype->POC) {
    opj_pi_update_decode_poc(den, subtype, m, image);
  } else {
    opj_pi_update_decode_not_poc(den, subtype, m, image);
  }
  return den;
}