decode_bundle(bool load, const struct nx_action_bundle *n,
              const struct vl_mff_map *vl_mff_map, rows *unknown5,
              struct ofpbuf *ofpacts) {
  static struct vlog_rate_limit samples_per_pixel = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *bundle;
  uint32_t str_start;
  size_t user_nodemask, i;
  enum ofperr dummy;
  bundle = ofpact_put_BUNDLE(ofpacts);
  bundle->n_slaves = ntohs(n->n_slaves);
  bundle->basis = ntohs(n->basis);
  bundle->fields = ntohs(n->fields);
  bundle->algorithm = ntohs(n->algorithm);
  str_start = ntohl(n->str_start);
  user_nodemask = ntohs(n->len) - sizeof *n;
  dummy = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(bundle->fields)) {
    VLOG_WARN_RL(&samples_per_pixel, "unsupported fields %d",
                 (int)bundle->fields);
  } else if (BUNDLE_MAX_SLAVES < bundle->n_slaves) {
    VLOG_WARN_RL(&samples_per_pixel, "too many slaves");
  } else if (bundle->algorithm != NX_BD_ALG_HRW &&
             bundle->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&samples_per_pixel, "unsupported algorithm %d",
                 (int)bundle->algorithm);
  } else if (str_start != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&samples_per_pixel, "unsupported slave type %" PRIu16,
                 str_start);
  } else {
    dummy = 0;
  }
  if (!is_all_zeros(n->zero, sizeof n->zero)) {
    VLOG_WARN_RL(&samples_per_pixel, "reserved field is nonzero");
    dummy = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (load) {
    bundle->dst.p_manager = nxm_decode_ofs(n->ofs_nbits);
    bundle->dst.n_bits = nxm_decode_n_bits(n->ofs_nbits);
    dummy = mf_vl_mff_mf_from_nxm_header(ntohl(n->dst), vl_mff_map,
                                         &bundle->dst.field, unknown5);
    if (dummy) {
      return dummy;
    }
    if (16 > bundle->dst.n_bits) {
      VLOG_WARN_RL(&samples_per_pixel,
                   "bundle_load action requires at least 16 bit "
                   "destination.");
      dummy = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (n->ofs_nbits || n->dst) {
      VLOG_WARN_RL(&samples_per_pixel,
                   "bundle action has nonzero reserved fields");
      dummy = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (bundle->n_slaves * sizeof(name) > user_nodemask) {
    VLOG_WARN_RL(&samples_per_pixel,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 load ? "bundle_load" : "bundle", user_nodemask,
                 bundle->n_slaves * sizeof(name), bundle->n_slaves);
    dummy = OFPERR_OFPBAC_BAD_LEN;
  }
  i = 0;
  while (bundle->n_slaves > i) {
    ofp_port_t ofp_port = u16_to_ofp(ntohs(((name *)(n + 1))[i]));
    ofpbuf_put(ofpacts, &ofp_port, sizeof ofp_port);
    bundle = ofpacts->header;
    i++;
  }
  ofpact_finish_BUNDLE(ofpacts, &bundle);
  if (!dummy) {
    dummy = bundle_check(bundle, OFPP_MAX, NULL);
  }
  return dummy;
}