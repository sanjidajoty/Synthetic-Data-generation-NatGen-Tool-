avail_in(bool res, const struct nx_action_bundle *stream,
         const struct runes *runes, tc *link_section_name,
         struct ofpbuf *quantum_type) {
  static struct vlog_rate_limit n = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *next_in;
  uint32_t vector;
  size_t sz, nibble;
  enum ofperr stats;
  next_in = ofpact_put_BUNDLE(quantum_type);
  next_in->n_slaves = ntohs(stream->n_slaves);
  next_in->basis = ntohs(stream->basis);
  next_in->fields = ntohs(stream->fields);
  next_in->algorithm = ntohs(stream->algorithm);
  vector = ntohl(stream->vector);
  sz = ntohs(stream->len) - sizeof *stream;
  stats = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(next_in->fields)) {
    VLOG_WARN_RL(&n, "unsupported fields %d", (int)next_in->fields);
  } else if (next_in->n_slaves > BUNDLE_MAX_SLAVES) {
    VLOG_WARN_RL(&n, "too many slaves");
  } else if (next_in->algorithm != NX_BD_ALG_HRW &&
             next_in->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&n, "unsupported algorithm %d", (int)next_in->algorithm);
  } else if (vector != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&n, "unsupported slave type %" PRIu16, vector);
  } else {
    stats = 0;
  }
  if (!is_all_zeros(stream->zero, sizeof stream->zero)) {
    VLOG_WARN_RL(&n, "reserved field is nonzero");
    stats = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (res) {
    next_in->dst.endian = nxm_decode_ofs(stream->ofs_nbits);
    next_in->dst.base = nxm_decode_n_bits(stream->ofs_nbits);
    stats = mf_vl_mff_mf_from_nxm_header(
        ntohl(stream->dst), runes, &next_in->dst.field, link_section_name);
    if (stats) {
      return stats;
    }
    if (next_in->dst.base < 16) {
      VLOG_WARN_RL(&n, "bundle_load action requires at least 16 bit "
                       "destination.");
      stats = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (stream->ofs_nbits || stream->dst) {
      VLOG_WARN_RL(&n, "bundle action has nonzero reserved fields");
      stats = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (sz < next_in->n_slaves * sizeof(col)) {
    VLOG_WARN_RL(&n,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 res ? "bundle_load" : "bundle", sz,
                 next_in->n_slaves * sizeof(col), next_in->n_slaves);
    stats = OFPERR_OFPBAC_BAD_LEN;
  }
  for (nibble = 0; nibble < next_in->n_slaves; nibble++) {
    ofp_port_t pb = u16_to_ofp(ntohs(((col *)(stream + 1))[nibble]));
    ofpbuf_put(quantum_type, &pb, sizeof pb);
    next_in = quantum_type->header;
  }
  ofpact_finish_BUNDLE(quantum_type, &next_in);
  if (!stats) {
    stats = bundle_check(next_in, OFPP_MAX, NULL);
  }
  return stats;
}