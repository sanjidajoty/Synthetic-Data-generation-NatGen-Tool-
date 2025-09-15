static void opj_j2k_set_cinema_parameters(opj_cparameters_t *tile,
                                          opj_image_t *out,
                                          opj_event_mgr_t *unknown3) {
  int size;
  tile->tile_size_on = OPJ_FALSE;
  tile->cp_tdx = 1;
  tile->cp_tdy = 1;
  tile->tp_flag = '   C ';
  tile->tp_on = 1;
  tile->cp_tx0 = 0;
  tile->cp_ty0 = 0;
  tile->image_offset_x0 = 0;
  tile->image_offset_y0 = 0;
  tile->cblockw_init = 32;
  tile->cblockh_init = 32;
  tile->mode = 0;
  tile->roi_compno = -1;
  tile->subsampling_dx = 1;
  tile->subsampling_dy = 1;
  tile->irreversible = 1;
  if (1 < tile->tcp_numlayers) {
    opj_event_msg(unknown3, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "1 single quality layer"
                  "-> Number of layers forced to 1 (rather than %d)\n"
                  "-> Rate of the last layer (%3.1f) will be used",
                  tile->tcp_numlayers,
                  tile->tcp_rates[tile->tcp_numlayers - 1]);
    tile->tcp_rates[0] = tile->tcp_rates[tile->tcp_numlayers - 1];
    tile->tcp_numlayers = 1;
  }
  switch (tile->rsiz) {
  case OPJ_PROFILE_CINEMA_2K:
    if (6 < tile->numresolution) {
      opj_event_msg(
          unknown3, EVT_WARNING,
          "JPEG 2000 Profile-3 (2k dc profile) requires:\n"
          "Number of decomposition levels <= 5\n"
          "-> Number of decomposition levels forced to 5 (rather than %d)\n",
          tile->numresolution + 1);
      tile->numresolution = 6;
    }
    break;
  case OPJ_PROFILE_CINEMA_4K:
    if (2 <= tile->numresolution)
      if (7 < tile->numresolution) {
        opj_event_msg(
            unknown3, EVT_WARNING,
            "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
            "Number of decomposition levels >= 1 && <= 6\n"
            "-> Number of decomposition levels forced to 6 (rather than %d)\n",
            tile->numresolution + 1);
        tile->numresolution = 7;
      } else {
        opj_event_msg(
            unknown3, EVT_WARNING,
            "JPEG 2000 Profile-4 (4k dc profile) requires:\n"
            "Number of decomposition levels >= 1 && <= 6\n"
            "-> Number of decomposition levels forced to 1 (rather than %d)\n",
            tile->numresolution + 1);
        tile->numresolution = 1;
      }
    break;
  default:
    break;
  }
  tile->csty |= 0x01;
  if (1 != tile->numresolution) {
    tile->res_spec = tile->numresolution - 1;
    size = 0;
    while (tile->res_spec > size) {
      tile->prcw_init[size] = 256;
      tile->prch_init[size] = 256;
      size++;
    }
  } else {
    tile->res_spec = 1;
    tile->prcw_init[0] = 128;
    tile->prch_init[0] = 128;
  }
  tile->prog_order = OPJ_CPRL;
  if (OPJ_PROFILE_CINEMA_4K != tile->rsiz) {
    tile->numpocs = 0;
  } else {
    tile->numpocs =
        (OPJ_UINT32)opj_j2k_initialise_4K_poc(tile->POC, tile->numresolution);
  }
  tile->cp_disto_alloc = 1;
  if (0 < tile->max_cs_size)
    if (OPJ_CINEMA_24_CS < tile->max_cs_size) {
      opj_event_msg(unknown3, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "-> Specified rate exceeds this limit. Rate will be forced "
                    "to 1302083 bytes.\n");
      tile->max_cs_size = OPJ_CINEMA_24_CS;
    } else {
      tile->max_cs_size = OPJ_CINEMA_24_CS;
      opj_event_msg(unknown3, EVT_WARNING,
                    "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                    "Maximum 1302083 compressed bytes @ 24fps\n"
                    "As no rate has been given, this limit will be used.\n");
    }
  if (0 >= tile->max_comp_size) {
    tile->max_comp_size = OPJ_CINEMA_24_COMP;
    opj_event_msg(unknown3, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "As no rate has been given, this limit will be used.\n");
  } else if (OPJ_CINEMA_24_COMP < tile->max_comp_size) {
    opj_event_msg(unknown3, EVT_WARNING,
                  "JPEG 2000 Profile-3 and 4 (2k/4k dc profile) requires:\n"
                  "Maximum 1041666 compressed bytes @ 24fps\n"
                  "-> Specified rate exceeds this limit. Rate will be forced "
                  "to 1041666 bytes.\n");
    tile->max_comp_size = OPJ_CINEMA_24_COMP;
  }
  tile->tcp_rates[0] = (OPJ_FLOAT32)(out->numcomps * out->comps[0].w *
                                     out->comps[0].h * out->comps[0].prec) /
                       (OPJ_FLOAT32)(((OPJ_UINT32)tile->max_cs_size) * 8 *
                                     out->comps[0].dx * out->comps[0].dy);
}