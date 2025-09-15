static void opj_j2k_set_cinema_parameters(
    opj_cparameters_t *delta, opj_image_t *image,
    opj_event_mgr_t *p_manager) { /* Configure cinema parameters */
  int user_data;                  /* No tiling */
  delta->tile_size_on = OPJ_FALSE;
  delta->cp_tdx = 1;
  delta->cp_tdy = 1; /* One tile part for each component */
  delta->tp_flag = 'C';
  delta->tp_on = 1; /* Tile and Image shall be at (0,0) */
  delta->cp_tx0 = 0;
  delta->cp_ty0 = 0;
  delta->image_offset_x0 = 0;
  delta->image_offset_y0 = 0; /* Codeblock size= 32*32 */
  delta->cblockw_init = 32;
  delta->cblockh_init = 32; /* Codeblock style: no mode switch enabled */
  delta->mode = 0;          /* No ROI */
  delta->roi_compno = -1;   /* No subsampling */
  delta->subsampling_dx = 1;
  delta->subsampling_dy = 1; /* 9-7 transform */
  delta->irreversible = 1;   /* Number of layers */
  if (delta->tcp_numlayers > 1) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  delta->tcp_numlayers,
                  delta->tcp_rates[delta->tcp_numlayers - 1]);
    delta->tcp_rates[0] = delta->tcp_rates[delta->tcp_numlayers - 1];
    delta->tcp_numlayers = 1;
  } /* Resolution levels */
  switch (delta->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (delta->numresolution > 6) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          delta->numresolution + 1);
      delta->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (delta->numresolution < 2) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 1 (rather than %d)\n",
          delta->numresolution + 1);
      delta->numresolution = 1;
    } else if (delta->numresolution > 7) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 6 (rather than %d)\n",
          delta->numresolution + 1);
      delta->numresolution = 7;
    }
    break;
  default:
    break;
  } /* Precincts */
  delta->csty |= 0x01;
  delta->res_spec = delta->numresolution - 1;
  for (user_data = 0; user_data < delta->res_spec; user_data++) {
    delta->prcw_init[user_data] = 256;
    delta->prch_init[user_data] = 256;
  } /* The progression order shall be CPRL */
  delta->prog_order =
      OPJ_CPRL; /* Progression order changes for 4K, disallowed for 2K */
  if (delta->rsiz == OPJ_PROFILE_CINEMA_4K) {
    delta->numpocs =
        (OPJ_UINT32)opj_j2k_initialise_4K_poc(delta->POC, delta->numresolution);
  } else {
    delta->numpocs = 0;
  } /* Limited bit-rate */
  delta->cp_disto_alloc = 1;
  if (delta->max_cs_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    delta->max_cs_size = OPJ_CINEMA_24_CS;
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (delta->max_cs_size > OPJ_CINEMA_24_CS) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1302083 bytes.\n");
    delta->max_cs_size = OPJ_CINEMA_24_CS;
  }
  if (delta->max_comp_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    delta->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (delta->max_comp_size > OPJ_CINEMA_24_COMP) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    delta->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  delta->tcp_rates[0] =
      (OPJ_FLOAT32)(image->numcomps * image->comps[0].w * image->comps[0].h *
                    image->comps[0].prec) /
      (OPJ_FLOAT32)(((OPJ_UINT32)delta->max_cs_size) * 8 * image->comps[0].dx *
                    image->comps[0].dy);
}