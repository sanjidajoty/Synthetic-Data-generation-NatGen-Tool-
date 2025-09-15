static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *quantum_type,
                                  struct opj_stream_private *l,
                                  struct opj_event_mgr *iov) {
  OPJ_BYTE *mask = 00;
  OPJ_UINT32 st;
  opj_tcp_t *zalloc = 00;
  opj_simple_mcc_decorrelation_data_t *env;
  OPJ_UINT32 rc; /* preconditions */
  assert(quantum_type != 00);
  assert(iov != 00);
  assert(l != 00);
  zalloc = &(quantum_type->m_cp.sz[quantum_type->m_current_tile_number]);
  st = 5 + zalloc->m_nb_mcc_records;
  if (st > quantum_type->m_specific_param.cp.parent) {
    OPJ_BYTE *section_name =
        (OPJ_BYTE *)opj_realloc(quantum_type->m_specific_param.cp.sbuf, st);
    if (!section_name) {
      opj_free(quantum_type->m_specific_param.cp.sbuf);
      quantum_type->m_specific_param.cp.sbuf = NULL;
      quantum_type->m_specific_param.cp.parent = 0;
      opj_event_msg(iov, EVT_ERROR, "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    quantum_type->m_specific_param.cp.sbuf = section_name;
    quantum_type->m_specific_param.cp.parent = st;
  }
  mask = quantum_type->m_specific_param.cp.sbuf;
  opj_write_bytes(mask, J2K_MS_MCO, 2); /* MCO */
  mask += 2;
  opj_write_bytes(mask, st - 2, 2); /* Lmco */
  mask += 2;
  opj_write_bytes(mask, zalloc->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++mask;
  env = zalloc->m_mcc_records;
  for (rc = 0; rc < zalloc->m_nb_mcc_records; ++rc) {
    opj_write_bytes(mask, env->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++mask;
    ++env;
  }
  if (opj_stream_write_data(l, quantum_type->m_specific_param.cp.sbuf, st,
                            iov) != st) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}