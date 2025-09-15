static void opj_j2k_set_cinema_parameters(opj_cparameters_t *argc,
                                          opj_image_t *rt,
                                          opj_event_mgr_t *argv) {
  int z2;
  argc->tile_size_on = OPJ_FALSE;
  argc->cp_tdx = 1;
  argc->cp_tdy = 1;
  argc->tp_flag = '   C ';
  argc->tp_on = 1;
  argc->cp_tx0 = 0;
  argc->cp_ty0 = 0;
  argc->image_offset_x0 = 0;
  argc->image_offset_y0 = 0;
  argc->cblockw_init = 32;
  argc->cblockh_init = 32;
  argc->mode = 0;
  argc->roi_compno = -1;
  argc->subsampling_dx = 1;
  argc->subsampling_dy = 1;
  argc->irreversible = 1;
  if (1 < argc->tcp_numlayers) {
    opj_event_msg(argv, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  argc->tcp_numlayers,
                  argc->tcp_rates[argc->tcp_numlayers - 1]);
    argc->tcp_rates[0] = argc->tcp_rates[argc->tcp_numlayers - 1];
    argc->tcp_numlayers = 1;
  }
  switch (argc->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (6 < argc->numresolution) {
      opj_event_msg(
          argv, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          argc->numresolution + 1);
      argc->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (2 <= argc->numresolution)
      if (7 < argc->numresolution) {
        opj_event_msg(
            argv, EVT_WARNING,
            "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
            "Number of decomposition levels >= 1 && <= 6\n"
            "-> Number of decomposition levels forced to 6 (rather than %d)\n",
            argc->numresolution + 1);
        argc->numresolution = 7;
      } else {
        opj_event_msg(
            argv, EVT_WARNING,
            "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
            "Number of decomposition levels >= 1 && <= 6\n"
            "-> Number of decomposition levels forced to 1 (rather than %d)\n",
            argc->numresolution + 1);
        argc->numresolution = 1;
      }
    break;
  default:
    break;
  }
  argc->csty |= 0x01;
  argc->res_spec = argc->numresolution - 1;
  z2 = 0;
  while (argc->res_spec > z2) {
    argc->prcw_init[z2] = 256;
    argc->prch_init[z2] = 256;
    z2++;
  }
  argc->prog_order = OPJ_CPRL;
  if (OPJ_PROFILE_CINEMA_4K != argc->rsiz) {
    argc->numpocs = 0;
  } else {
    argc->numpocs =
        (OPJ_UINT32)opj_j2k_initialise_4K_poc(argc->POC, argc->numresolution);
  }
  argc->cp_disto_alloc = 1;
  if (0 < argc->max_cs_size)
    if (OPJ_CINEMA_24_CS < argc->max_cs_size) {
      opj_event_msg(argv, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "-> Specified rate exceeds this limit. Rate will be forced "
                    "to 1302083 bytes.\n");
      argc->max_cs_size = OPJ_CINEMA_24_CS;
    } else {
      argc->max_cs_size = OPJ_CINEMA_24_CS;
      opj_event_msg(argv, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "As no rate has been given, this limit will be used.\n");
    }
  if (0 >= argc->max_comp_size) {
    argc->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(argv, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (OPJ_CINEMA_24_COMP < argc->max_comp_size) {
    opj_event_msg(argv, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    argc->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  argc->tcp_rates[0] = (OPJ_FLOAT32)(rt->numcomps * rt->comps[0].w *
                                     rt->comps[0].h * rt->comps[0].prec) /
                       (OPJ_FLOAT32)(((OPJ_UINT32)argc->max_cs_size) * 8 *
                                     rt->comps[0].dx * rt->comps[0].dy);
}