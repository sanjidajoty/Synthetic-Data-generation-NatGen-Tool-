static void opj_j2k_set_cinema_parameters(
    opj_cparameters_t *blue_primary, opj_image_t *delta,
    opj_event_mgr_t *tv_usec) { /* Configure cinema parameters */
  int seg;                      /* No tiling */
  blue_primary->tile_size_on = OPJ_FALSE;
  blue_primary->cp_tdx = 1;
  blue_primary->cp_tdy = 1; /* One tile part for each component */
  blue_primary->tp_flag = 'C';
  blue_primary->tp_on = 1; /* Tile and Image shall be at (0,0) */
  blue_primary->cp_tx0 = 0;
  blue_primary->cp_ty0 = 0;
  blue_primary->image_offset_x0 = 0;
  blue_primary->image_offset_y0 = 0; /* Codeblock size= 32*32 */
  blue_primary->cblockw_init = 32;
  blue_primary->cblockh_init = 32; /* Codeblock style: no mode switch enabled */
  blue_primary->mode = 0;          /* No ROI */
  blue_primary->roi_compno = -1;   /* No subsampling */
  blue_primary->subsampling_dx = 1;
  blue_primary->subsampling_dy = 1; /* 9-7 transform */
  blue_primary->irreversible = 1;   /* Number of layers */
  if (blue_primary->tcp_numlayers > 1) {
    opj_event_msg(tv_usec, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  blue_primary->tcp_numlayers,
                  blue_primary->tcp_rates[blue_primary->tcp_numlayers - 1]);
    blue_primary->tcp_rates[0] =
        blue_primary->tcp_rates[blue_primary->tcp_numlayers - 1];
    blue_primary->tcp_numlayers = 1;
  } /* Resolution levels */
  switch (blue_primary->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (blue_primary->numresolution > 6) {
      opj_event_msg(
          tv_usec, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          blue_primary->numresolution + 1);
      blue_primary->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (blue_primary->numresolution < 2) {
      opj_event_msg(
          tv_usec, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 1 (rather than %d)\n",
          blue_primary->numresolution + 1);
      blue_primary->numresolution = 1;
    } else if (blue_primary->numresolution > 7) {
      opj_event_msg(
          tv_usec, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 6 (rather than %d)\n",
          blue_primary->numresolution + 1);
      blue_primary->numresolution = 7;
    }
    break;
  default:
    break;
  } /* Precincts */
  blue_primary->csty |= 0x01;
  if (blue_primary->numresolution == 1) {
    blue_primary->res_spec = 1;
    blue_primary->prcw_init[0] = 128;
    blue_primary->prch_init[0] = 128;
  } else {
    blue_primary->res_spec = blue_primary->numresolution - 1;
    for (seg = 0; seg < blue_primary->res_spec; seg++) {
      blue_primary->prcw_init[seg] = 256;
      blue_primary->prch_init[seg] = 256;
    }
  } /* The progression order shall be CPRL */
  blue_primary->prog_order =
      OPJ_CPRL; /* Progression order changes for 4K, disallowed for 2K */
  if (blue_primary->rsiz == OPJ_PROFILE_CINEMA_4K) {
    blue_primary->numpocs = (OPJ_UINT32)opj_j2k_initialise_4K_poc(
        blue_primary->POC, blue_primary->numresolution);
  } else {
    blue_primary->numpocs = 0;
  } /* Limited bit-rate */
  blue_primary->cp_disto_alloc = 1;
  if (blue_primary->max_cs_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    blue_primary->max_cs_size = OPJ_CINEMA_24_CS;
    opj_event_msg(tv_usec, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (blue_primary->max_cs_size > OPJ_CINEMA_24_CS) {
    opj_event_msg(tv_usec, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1302083 bytes.\n");
    blue_primary->max_cs_size = OPJ_CINEMA_24_CS;
  }
  if (blue_primary->max_comp_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    blue_primary->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(tv_usec, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (blue_primary->max_comp_size > OPJ_CINEMA_24_COMP) {
    opj_event_msg(tv_usec, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    blue_primary->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  blue_primary->tcp_rates[0] =
      (OPJ_FLOAT32)(delta->numcomps * delta->comps[0].w * delta->comps[0].h *
                    delta->comps[0].prec) /
      (OPJ_FLOAT32)(((OPJ_UINT32)blue_primary->max_cs_size) * 8 *
                    delta->comps[0].dx * delta->comps[0].dy);
}