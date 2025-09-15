static void opj_j2k_set_cinema_parameters(opj_cparameters_t *compno,
                                          opj_image_t *a,
                                          opj_event_mgr_t *p_manager) {
  int i;
  compno->tile_size_on = OPJ_FALSE;
  compno->cp_tdx = 1;
  compno->cp_tdy = 1;
  compno->tp_flag = '   C ';
  compno->tp_on = 1;
  compno->cp_tx0 = 0;
  compno->cp_ty0 = 0;
  compno->image_offset_x0 = 0;
  compno->image_offset_y0 = 0;
  compno->cblockw_init = 32;
  compno->cblockh_init = 32;
  compno->mode = 0;
  compno->roi_compno = -1;
  compno->subsampling_dx = 1;
  compno->subsampling_dy = 1;
  compno->irreversible = 1;
  if (1 < compno->tcp_numlayers) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  compno->tcp_numlayers,
                  compno->tcp_rates[compno->tcp_numlayers - 1]);
    compno->tcp_rates[0] = compno->tcp_rates[compno->tcp_numlayers - 1];
    compno->tcp_numlayers = 1;
  }
  switch (compno->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (compno->numresolution > 6) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          compno->numresolution + 1);
      compno->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (compno->numresolution < 2) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 1 (rather than %d)\n",
          compno->numresolution + 1);
      compno->numresolution = 1;
    } else if (compno->numresolution > 7) {
      opj_event_msg(
          p_manager, EVT_WARNING,
          "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
          "Number of decomposition levels >= 1 && <= 6\n"
          "-> Number of decomposition levels forced to 6 (rather than %d)\n",
          compno->numresolution + 1);
      compno->numresolution = 7;
    }
    break;
  default:
    break;
  }
  compno->csty |= 0x01;
  if (1 != compno->numresolution) {
    compno->res_spec = compno->numresolution - 1;
    i = 0;
    while (i < compno->res_spec) {
      compno->prcw_init[i] = 256;
      compno->prch_init[i] = 256;
      i++;
    }
  } else {
    compno->res_spec = 1;
    compno->prcw_init[0] = 128;
    compno->prch_init[0] = 128;
  }
  compno->prog_order = OPJ_CPRL;
  if (OPJ_PROFILE_CINEMA_4K != compno->rsiz) {
    compno->numpocs = 0;
  } else {
    compno->numpocs = (OPJ_UINT32)opj_j2k_initialise_4K_poc(
        compno->POC, compno->numresolution);
  }
  compno->cp_disto_alloc = 1;
  if (0 < compno->max_cs_size)
    if (OPJ_CINEMA_24_CS < compno->max_cs_size) {
      opj_event_msg(p_manager, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "-> Specified rate exceeds this limit. Rate will be forced "
                    "to 1302083 bytes.\n");
      compno->max_cs_size = OPJ_CINEMA_24_CS;
    } else {
      compno->max_cs_size = OPJ_CINEMA_24_CS;
      opj_event_msg(p_manager, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "As no rate has been given, this limit will be used.\n");
    }
  if (0 >= compno->max_comp_size) {
    compno->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (compno->max_comp_size > OPJ_CINEMA_24_COMP) {
    opj_event_msg(p_manager, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    compno->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  compno->tcp_rates[0] = (OPJ_FLOAT32)(a->numcomps * a->comps[0].w *
                                       a->comps[0].h * a->comps[0].prec) /
                         (OPJ_FLOAT32)(((OPJ_UINT32)compno->max_cs_size) * 8 *
                                       a->comps[0].dx * a->comps[0].dy);
}