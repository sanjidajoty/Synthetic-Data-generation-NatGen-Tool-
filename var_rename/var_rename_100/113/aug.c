static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *owner,
                                  struct opj_stream_private *tmp2,
                                  struct opj_event_mgr *pchg) {
  OPJ_BYTE *bytes = 00;
  OPJ_UINT32 swap;
  opj_tcp_t *tv = 00;
  opj_simple_mcc_decorrelation_data_t *index;
  OPJ_UINT32 str; /* preconditions */
  assert(owner != 00);
  assert(pchg != 00);
  assert(tmp2 != 00);
  tv = &(owner->m_cp.scan[owner->m_current_tile_number]);
  bytes = owner->m_specific_param.path.fs;
  swap = 5 + tv->m_nb_mcc_records;
  if (swap > owner->m_specific_param.path.white_point) {
    OPJ_BYTE *address =
        (OPJ_BYTE *)opj_realloc(owner->m_specific_param.path.fs, swap);
    if (!address) {
      opj_free(owner->m_specific_param.path.fs);
      owner->m_specific_param.path.fs = NULL;
      owner->m_specific_param.path.white_point = 0;
      opj_event_msg(pchg, EVT_ERROR, "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    owner->m_specific_param.path.fs = address;
    owner->m_specific_param.path.white_point = swap;
  }
  opj_write_bytes(bytes, J2K_MS_MCO, 2); /* MCO */
  bytes += 2;
  opj_write_bytes(bytes, swap - 2, 2); /* Lmco */
  bytes += 2;
  opj_write_bytes(bytes, tv->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++bytes;
  index = tv->m_mcc_records;
  for (str = 0; str < tv->m_nb_mcc_records; ++str) {
    opj_write_bytes(bytes, index->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++bytes;
    ++index;
  }
  if (opj_stream_write_data(tmp2, owner->m_specific_param.path.fs, swap,
                            pchg) != swap) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}