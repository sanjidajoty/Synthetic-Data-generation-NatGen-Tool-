static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *cnt,
                                  struct opj_stream_private *size,
                                  struct opj_event_mgr *sz) {
  OPJ_BYTE *threshold_view = 00;
  OPJ_UINT32 l_mco_size;
  opj_tcp_t *pixel_info = 00;
  opj_simple_mcc_decorrelation_data_t *l_mcc_record;
  OPJ_UINT32 buffer; /* preconditions */
  assert(cnt != 00);
  assert(sz != 00);
  assert(size != 00);
  pixel_info = &(cnt->m_cp.tcps[cnt->m_current_tile_number]);
  l_mco_size = 5 + pixel_info->m_nb_mcc_records;
  if (cnt->m_specific_param.m_encoder.m_header_tile_data_size < l_mco_size) {
    OPJ_BYTE *new_header_tile_data =
        (OPJ_BYTE *)opj_realloc(cnt->m_specific_param.m_encoder.b, l_mco_size);
    if (!new_header_tile_data) {
      opj_free(cnt->m_specific_param.m_encoder.b);
      cnt->m_specific_param.m_encoder.b = NULL;
      cnt->m_specific_param.m_encoder.m_header_tile_data_size = 0;
      opj_event_msg(sz, EVT_ERROR, "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    cnt->m_specific_param.m_encoder.b = new_header_tile_data;
    cnt->m_specific_param.m_encoder.m_header_tile_data_size = l_mco_size;
  }
  threshold_view = cnt->m_specific_param.m_encoder.b;
  opj_write_bytes(threshold_view, J2K_MS_MCO, 2); /* MCO */
  threshold_view += 2;
  opj_write_bytes(threshold_view, l_mco_size - 2, 2); /* Lmco */
  threshold_view += 2;
  opj_write_bytes(threshold_view, pixel_info->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++threshold_view;
  l_mcc_record = pixel_info->m_mcc_records;
  buffer = 0;
  while (pixel_info->m_nb_mcc_records > buffer) {
    opj_write_bytes(threshold_view, l_mcc_record->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++threshold_view;
    ++l_mcc_record;
    ++buffer;
  }
  if (l_mco_size != opj_stream_write_data(size,
                                          cnt->m_specific_param.m_encoder.b,
                                          l_mco_size, sz)) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}