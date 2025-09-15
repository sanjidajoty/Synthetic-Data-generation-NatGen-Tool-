src_size(bool avail_in, const struct nx_action_bundle *nab,
         const struct packets *packets, uint64_t *mrb, struct ofpbuf *rs) {
  static struct vlog_rate_limit rl = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *bundle;
  uint32_t w;
  size_t slaves_size, cmd;
  enum ofperr line;
  bundle = ofpact_put_BUNDLE(rs);
  bundle->n_slaves = ntohs(nab->n_slaves);
  bundle->basis = ntohs(nab->basis);
  bundle->fields = ntohs(nab->fields);
  bundle->algorithm = ntohs(nab->algorithm);
  w = ntohl(nab->w);
  slaves_size = ntohs(nab->len) - sizeof *nab;
  line = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(bundle->fields)) {
    VLOG_WARN_RL(&rl, "unsupported fields %d", (int)bundle->fields);
  } else if (bundle->n_slaves > BUNDLE_MAX_SLAVES) {
    VLOG_WARN_RL(&rl, "too many slaves");
  } else if (bundle->algorithm != NX_BD_ALG_HRW &&
             bundle->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&rl, "unsupported algorithm %d", (int)bundle->algorithm);
  } else if (w != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&rl, "unsupported slave type %" PRIu16, w);
  } else {
    line = 0;
  }
  if (!is_all_zeros(nab->zero, sizeof nab->zero)) {
    VLOG_WARN_RL(&rl, "reserved field is nonzero");
    line = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (avail_in) {
    bundle->dst.ofs = nxm_decode_ofs(nab->ofs_nbits);
    bundle->dst.n_bits = nxm_decode_n_bits(nab->ofs_nbits);
    line = mf_vl_mff_mf_from_nxm_header(ntohl(nab->dst), packets,
                                        &bundle->dst.field, mrb);
    if (line) {
      return line;
    }
    if (bundle->dst.n_bits < 16) {
      VLOG_WARN_RL(&rl, "bundle_load action requires at least 16 bit "
                        "destination.");
      line = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (nab->ofs_nbits || nab->dst) {
      VLOG_WARN_RL(&rl, "bundle action has nonzero reserved fields");
      line = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (slaves_size < bundle->n_slaves * sizeof(copy)) {
    VLOG_WARN_RL(&rl,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 avail_in ? "bundle_load" : "bundle", slaves_size,
                 bundle->n_slaves * sizeof(copy), bundle->n_slaves);
    line = OFPERR_OFPBAC_BAD_LEN;
  } else {
    for (cmd = 0; cmd < bundle->n_slaves; cmd++) {
      ofp_port_t ofp_port = u16_to_ofp(ntohs(((copy *)(nab + 1))[cmd]));
      ofpbuf_put(rs, &ofp_port, sizeof ofp_port);
      bundle = rs->header;
    }
  }
  ofpact_finish_BUNDLE(rs, &bundle);
  if (!line) {
    line = bundle_check(bundle, OFPP_MAX, NULL);
  }
  return line;
}