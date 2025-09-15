static void opj_j2k_set_cinema_parameters(opj_cparameters_t *token,
                                          opj_image_t *image,
                                          opj_event_mgr_t *p_manager) {
  int self;
  token->tile_size_on = OPJ_FALSE;
  token->cp_tdx = 1;
  token->cp_tdy = 1;
  token->tp_flag = '   C ';
  token->tp_on = 1;
  token->cp_tx0 = 0;
  token->cp_ty0 = 0;
  token->image_offset_x0 = 0;
  token->image_offset_y0 = 0;
  token->cblockw_init = 32;
  token->cblockh_init = 32;
  token->mode = 0;
  token->roi_compno = -1;
  token->subsampling_dx = 1;
  token->subsampling_dy = 1;
  token->irreversible = 1;
  if (1 < token->tcp_numlayers) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  token->tcp_numlayers,
                  token->tcp_rates[token->tcp_numlayers - 1]);
    token->tcp_rates[0] = token->tcp_rates[token->tcp_numlayers - 1];
    token->tcp_numlayers = 1;
  }
  switch (token->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (token->numresolution > 6) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          token->numresolution + 1);
      token->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (token->numresolution < 2) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 1 (rather than %d)\n",
          token->numresolution + 1);
      token->numresolution = 1;
    } else if (token->numresolution > 7) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 6 (rather than %d)\n",
          token->numresolution + 1);
      token->numresolution = 7;
    }
    break;
  default:
    break;
  }
  token->csty |= 0x01;
  token->res_spec = token->numresolution - 1;
  self = 0;
  while (token->res_spec > self) {
    token->prcw_init[self] = 256;
    token->prch_init[self] = 256;
    self++;
  }
  token->prog_order = OPJ_CPRL;
  if (OPJ_PROFILE_CINEMA_4K != token->rsiz) {
    token->numpocs = 0;
  } else {
    token->numpocs =
        (OPJ_UINT32)opj_j2k_initialise_4K_poc(token->POC, token->numresolution);
  }
  token->cp_disto_alloc = 1;
  if (0 < token->max_cs_size)
    if (token->max_cs_size > OPJ_CINEMA_24_CS) {
      opj_event_msg(p_manager, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "-> Specified rate exceeds this limit. Rate will be forced "
                    "to 1302083 bytes.\n");
      token->max_cs_size = OPJ_CINEMA_24_CS;
    } else {
      token->max_cs_size = OPJ_CINEMA_24_CS;
      opj_event_msg(p_manager, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "As no rate has been given, this limit will be used.\n");
    }
  if (0 >= token->max_comp_size) {
    token->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (token->max_comp_size > OPJ_CINEMA_24_COMP) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    token->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  token->tcp_rates[0] =
      (OPJ_FLOAT32)(image->numcomps * image->comps[0].w * image->comps[0].h *
                    image->comps[0].prec) /
      (OPJ_FLOAT32)(((OPJ_UINT32)token->max_cs_size) * 8 * image->comps[0].dx *
                    image->comps[0].dy);
}