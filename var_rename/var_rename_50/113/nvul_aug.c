static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *zalloc,
                                  struct opj_stream_private *sc,
                                  struct opj_event_mgr *p_manager) {
  OPJ_BYTE *height = 00;
  OPJ_UINT32 l_mco_size;
  opj_tcp_t *config = 00;
  opj_simple_mcc_decorrelation_data_t *l_mcc_record;
  OPJ_UINT32 i; /* preconditions */
  assert(zalloc != 00);
  assert(p_manager != 00);
  assert(sc != 00);
  config = &(zalloc->m_cp.tcps[zalloc->m_current_tile_number]);
  l_mco_size = 5 + config->m_nb_mcc_records;
  if (l_mco_size > zalloc->m_specific_param.unknown2.m_header_tile_data_size) {
    OPJ_BYTE *resno = (OPJ_BYTE *)opj_realloc(
        zalloc->m_specific_param.unknown2.list, l_mco_size);
    if (!resno) {
      opj_free(zalloc->m_specific_param.unknown2.list);
      zalloc->m_specific_param.unknown2.list = NULL;
      zalloc->m_specific_param.unknown2.m_header_tile_data_size = 0;
      opj_event_msg(p_manager, EVT_ERROR,
                    "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    zalloc->m_specific_param.unknown2.list = resno;
    zalloc->m_specific_param.unknown2.m_header_tile_data_size = l_mco_size;
  }
  height = zalloc->m_specific_param.unknown2.list;
  opj_write_bytes(height, J2K_MS_MCO, 2); /* MCO */
  height += 2;
  opj_write_bytes(height, l_mco_size - 2, 2); /* Lmco */
  height += 2;
  opj_write_bytes(height, config->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++height;
  l_mcc_record = config->m_mcc_records;
  for (i = 0; i < config->m_nb_mcc_records; ++i) {
    opj_write_bytes(height, l_mcc_record->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++height;
    ++l_mcc_record;
  }
  if (opj_stream_write_data(sc, zalloc->m_specific_param.unknown2.list,
                            l_mco_size, p_manager) != l_mco_size) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}