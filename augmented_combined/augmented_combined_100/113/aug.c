static OPJ_BOOL opj_j2k_write_mco(opj_j2k_t *uid,
                                  struct opj_stream_private *quantum,
                                  struct opj_event_mgr *ctx) {
  OPJ_BYTE *config = 00;
  OPJ_UINT32 iov_base;
  opj_tcp_t *tid = 00;
  opj_simple_mcc_decorrelation_data_t *rpy;
  OPJ_UINT32 ch; /* preconditions */
  assert(00 != uid);
  assert(00 != ctx);
  assert(00 != quantum);
  tid = &(uid->m_cp.width[uid->m_current_tile_number]);
  config = uid->m_specific_param.reg.bits;
  iov_base = 5 + tid->m_nb_mcc_records;
  if (uid->m_specific_param.reg.number_pixels < iov_base) {
    OPJ_BYTE *zfree =
        (OPJ_BYTE *)opj_realloc(uid->m_specific_param.reg.bits, iov_base);
    if (!zfree) {
      opj_free(uid->m_specific_param.reg.bits);
      uid->m_specific_param.reg.bits = NULL;
      uid->m_specific_param.reg.number_pixels = 0;
      opj_event_msg(ctx, EVT_ERROR, "Not enough memory to write MCO marker\n");
      return OPJ_FALSE;
    }
    uid->m_specific_param.reg.bits = zfree;
    uid->m_specific_param.reg.number_pixels = iov_base;
  }
  opj_write_bytes(config, J2K_MS_MCO, 2); /* MCO */
  config += 2;
  opj_write_bytes(config, iov_base - 2, 2); /* Lmco */
  config += 2;
  opj_write_bytes(config, tid->m_nb_mcc_records,
                  1); /* Nmco : only one tranform stage*/
  ++config;
  rpy = tid->m_mcc_records;
  ch = 0;
  while (tid->m_nb_mcc_records > ch) {
    opj_write_bytes(config, rpy->m_index,
                    1); /* Imco -> use the mcc indicated by 1*/
    ++config;
    ++rpy;
    ++ch;
  }
  if (iov_base != opj_stream_write_data(quantum, uid->m_specific_param.reg.bits,
                                        iov_base, ctx)) {
    return OPJ_FALSE;
  }
  return OPJ_TRUE;
}