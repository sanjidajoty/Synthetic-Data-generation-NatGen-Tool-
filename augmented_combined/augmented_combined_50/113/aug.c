static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *bytes_per_pixel,
                                  struct opj_stream_private *map,
                                  struct opj_event_mgr *compno) {
  OPJ_BYTE *l_current_data = 00;
  OPJ_UINT32 l_mco_size;
  opj_tcp_t *l_tcp = 00;
  opj_simple_mcc_decorrelation_data_t *l_mcc_record;
  OPJ_UINT32 repeat; /* preconditions */
  assert(bytes_per_pixel != 00);
  assert(compno != 00);
  assert(map != 00);
  l_tcp = &(bytes_per_pixel->m_cp.fs[bytes_per_pixel->m_current_tile_number]);
  l_current_data = bytes_per_pixel->m_specific_param.m_encoder.success;
  l_mco_size = 5 + l_tcp->m_nb_mcc_records;
  if (bytes_per_pixel->m_specific_param.m_encoder.mm < l_mco_size) {
    OPJ_BYTE *new_header_tile_data = (OPJ_BYTE *)opj_realloc(
        bytes_per_pixel->m_specific_param.m_encoder.success, l_mco_size);
    if (!new_header_tile_data) {
      opj_free(bytes_per_pixel->m_specific_param.m_encoder.success);
      bytes_per_pixel->m_specific_param.m_encoder.success = NULL;
      bytes_per_pixel->m_specific_param.m_encoder.mm = 0;
      opj_event_msg(compno, EVT_ERROR,
                    "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    bytes_per_pixel->m_specific_param.m_encoder.success = new_header_tile_data;
    bytes_per_pixel->m_specific_param.m_encoder.mm = l_mco_size;
  }
  opj_write_bytes(l_current_data, J2K_MS_MCO, 2); /* MCO */
  l_current_data += 2;
  opj_write_bytes(l_current_data, l_mco_size - 2, 2); /* Lmco */
  l_current_data += 2;
  opj_write_bytes(l_current_data, l_tcp->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++l_current_data;
  l_mcc_record = l_tcp->m_mcc_records;
  repeat = 0;
  while (l_tcp->m_nb_mcc_records > repeat) {
    opj_write_bytes(l_current_data, l_mcc_record->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++l_current_data;
    ++l_mcc_record;
    ++repeat;
  }
  if (l_mco_size !=
      opj_stream_write_data(map,
                            bytes_per_pixel->m_specific_param.m_encoder.success,
                            l_mco_size, compno)) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}