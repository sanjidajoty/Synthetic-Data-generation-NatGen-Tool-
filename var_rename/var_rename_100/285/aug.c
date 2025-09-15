static void opj_j2k_set_cinema_parameters(
    opj_cparameters_t *compression, opj_image_t *proc,
    opj_event_mgr_t *std) { /* Configure cinema parameters */
  int next_out;             /* No tiling */
  compression->tile_size_on = OPJ_FALSE;
  compression->cp_tdx = 1;
  compression->cp_tdy = 1; /* One tile part for each component */
  compression->tp_flag = 'C';
  compression->tp_on = 1; /* Tile and Image shall be at (0,0) */
  compression->cp_tx0 = 0;
  compression->cp_ty0 = 0;
  compression->image_offset_x0 = 0;
  compression->image_offset_y0 = 0; /* Codeblock size= 32*32 */
  compression->cblockw_init = 32;
  compression->cblockh_init = 32; /* Codeblock style: no mode switch enabled */
  compression->mode = 0;          /* No ROI */
  compression->roi_compno = -1;   /* No subsampling */
  compression->subsampling_dx = 1;
  compression->subsampling_dy = 1; /* 9-7 transform */
  compression->irreversible = 1;   /* Number of layers */
  if (compression->tcp_numlayers > 1) {
    opj_event_msg(std, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  compression->tcp_numlayers,
                  compression->tcp_rates[compression->tcp_numlayers - 1]);
    compression->tcp_rates[0] =
        compression->tcp_rates[compression->tcp_numlayers - 1];
    compression->tcp_numlayers = 1;
  } /* Resolution levels */
  switch (compression->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (compression->numresolution > 6) {
      opj_event_msg(
          std, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          compression->numresolution + 1);
      compression->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (compression->numresolution < 2) {
      opj_event_msg(
          std, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 1 (rather than %d)\n",
          compression->numresolution + 1);
      compression->numresolution = 1;
    } else if (compression->numresolution > 7) {
      opj_event_msg(
          std, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 6 (rather than %d)\n",
          compression->numresolution + 1);
      compression->numresolution = 7;
    }
    break;
  default:
    break;
  } /* Precincts */
  compression->csty |= 0x01;
  compression->res_spec = compression->numresolution - 1;
  for (next_out = 0; next_out < compression->res_spec; next_out++) {
    compression->prcw_init[next_out] = 256;
    compression->prch_init[next_out] = 256;
  } /* The progression order shall be CPRL */
  compression->prog_order =
      OPJ_CPRL; /* Progression order changes for 4K, disallowed for 2K */
  if (compression->rsiz == OPJ_PROFILE_CINEMA_4K) {
    compression->numpocs = (OPJ_UINT32)opj_j2k_initialise_4K_poc(
        compression->POC, compression->numresolution);
  } else {
    compression->numpocs = 0;
  } /* Limited bit-rate */
  compression->cp_disto_alloc = 1;
  if (compression->max_cs_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    compression->max_cs_size = OPJ_CINEMA_24_CS;
    opj_event_msg(std, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (compression->max_cs_size > OPJ_CINEMA_24_CS) {
    opj_event_msg(std, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1302083 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1302083 bytes.\n");
    compression->max_cs_size = OPJ_CINEMA_24_CS;
  }
  if (compression->max_comp_size <=
      0) { /* No rate has been introduced, 24 fps is assumed */
    compression->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(std, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (compression->max_comp_size > OPJ_CINEMA_24_COMP) {
    opj_event_msg(std, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    compression->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  compression->tcp_rates[0] =
      (OPJ_FLOAT32)(proc->numcomps * proc->comps[0].w * proc->comps[0].h *
                    proc->comps[0].prec) /
      (OPJ_FLOAT32)(((OPJ_UINT32)compression->max_cs_size) * 8 *
                    proc->comps[0].dx * proc->comps[0].dy);
}