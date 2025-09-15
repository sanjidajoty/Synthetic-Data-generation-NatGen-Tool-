static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *x, struct opj_stream_private *ch,
                                  struct opj_event_mgr *p_manager) {
  OPJ_BYTE *l_current_data = 00;
  OPJ_UINT32 vector;
  opj_tcp_t *l_tcp = 00;
  opj_simple_mcc_decorrelation_data_t *metadata;
  OPJ_UINT32 i; /* preconditions */
  assert(x != 00);
  assert(p_manager != 00);
  assert(ch != 00);
  l_tcp = &(x->m_cp.tcps[x->m_current_tile_number]);
  l_current_data = x->m_specific_param.order.op;
  vector = 5 + l_tcp->m_nb_mcc_records;
  if (vector > x->m_specific_param.order.m_header_tile_data_size) {
    OPJ_BYTE *l_tcp =
        (OPJ_BYTE *)opj_realloc(x->m_specific_param.order.op, vector);
    if (!l_tcp) {
      opj_free(x->m_specific_param.order.op);
      x->m_specific_param.order.op = NULL;
      x->m_specific_param.order.m_header_tile_data_size = 0;
      opj_event_msg(p_manager, EVT_ERROR,
                    "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    x->m_specific_param.order.op = l_tcp;
    x->m_specific_param.order.m_header_tile_data_size = vector;
  }
  opj_write_bytes(l_current_data, J2K_MS_MCO, 2); /* MCO */
  l_current_data += 2;
  opj_write_bytes(l_current_data, vector - 2, 2); /* Lmco */
  l_current_data += 2;
  opj_write_bytes(l_current_data, l_tcp->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++l_current_data;
  metadata = l_tcp->m_mcc_records;
  for (i = 0; i < l_tcp->m_nb_mcc_records; ++i) {
    opj_write_bytes(l_current_data, metadata->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++l_current_data;
    ++metadata;
  }
  if (opj_stream_write_data(ch, x->m_specific_param.order.op, vector,
                            p_manager) != vector) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}