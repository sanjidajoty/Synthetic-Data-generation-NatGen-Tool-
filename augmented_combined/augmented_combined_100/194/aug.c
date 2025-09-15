intf(bool min, const struct nx_action_bundle *tag_value,
     const struct iter *iter, avctx *y, struct ofpbuf *ses) {
  static struct vlog_rate_limit param = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *pmt;
  uint32_t size_t;
  size_t number_colors, uid;
  enum ofperr ptr;
  pmt = ofpact_put_BUNDLE(ses);
  pmt->n_slaves = ntohs(tag_value->n_slaves);
  pmt->basis = ntohs(tag_value->basis);
  pmt->fields = ntohs(tag_value->fields);
  pmt->algorithm = ntohs(tag_value->algorithm);
  size_t = ntohl(tag_value->size_t);
  number_colors = ntohs(tag_value->len) - sizeof *tag_value;
  ptr = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(pmt->fields)) {
    VLOG_WARN_RL(&param, "unsupported fields %d", (int)pmt->fields);
  } else if (BUNDLE_MAX_SLAVES < pmt->n_slaves) {
    VLOG_WARN_RL(&param, "too many slaves");
  } else if (NX_BD_ALG_HRW != pmt->algorithm &&
             NX_BD_ALG_ACTIVE_BACKUP != pmt->algorithm) {
    VLOG_WARN_RL(&param, "unsupported algorithm %d", (int)pmt->algorithm);
  } else if (mf_nxm_header(MFF_IN_PORT) != size_t) {
    VLOG_WARN_RL(&param, "unsupported slave type %" PRIu16, size_t);
  } else {
    ptr = 0;
  }
  if (!is_all_zeros(tag_value->zero, sizeof tag_value->zero)) {
    VLOG_WARN_RL(&param, "reserved field is nonzero");
    ptr = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (min) {
    pmt->dst.tid = nxm_decode_ofs(tag_value->ofs_nbits);
    pmt->dst.needle = nxm_decode_n_bits(tag_value->ofs_nbits);
    ptr = mf_vl_mff_mf_from_nxm_header(ntohl(tag_value->dst), iter,
                                       &pmt->dst.field, y);
    if (ptr) {
      return ptr;
    }
    if (16 > pmt->dst.needle) {
      VLOG_WARN_RL(&param, "bundle_load action requires at least 16 bit "
                           "destination.");
      ptr = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (tag_value->ofs_nbits || tag_value->dst) {
      VLOG_WARN_RL(&param, "bundle action has nonzero reserved fields");
      ptr = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (pmt->n_slaves * sizeof(timestamp) > number_colors) {
    VLOG_WARN_RL(&param,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 min ? "bundle_load" : "bundle", number_colors,
                 pmt->n_slaves * sizeof(timestamp), pmt->n_slaves);
    ptr = OFPERR_OFPBAC_BAD_LEN;
  }
  uid = 0;
  while (pmt->n_slaves > uid) {
    ofp_port_t infile = u16_to_ofp(ntohs(((timestamp *)(tag_value + 1))[uid]));
    ofpbuf_put(ses, &infile, sizeof infile);
    pmt = ses->header;
    uid++;
  }
  ofpact_finish_BUNDLE(ses, &pmt);
  if (!ptr) {
    ptr = bundle_check(pmt, OFPP_MAX, NULL);
  }
  return ptr;
}