notification(bool dst, const struct nx_action_bundle *map,
             const struct csum *csum, next_in *maxcount, struct ofpbuf *rows) {
  static struct vlog_rate_limit self = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *af;
  uint32_t pair;
  size_t quantum, out_len;
  enum ofperr np;
  af = ofpact_put_BUNDLE(rows);
  af->n_slaves = ntohs(map->n_slaves);
  af->basis = ntohs(map->basis);
  af->fields = ntohs(map->fields);
  af->algorithm = ntohs(map->algorithm);
  pair = ntohl(map->pair);
  quantum = ntohs(map->len) - sizeof *map;
  np = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(af->fields)) {
    VLOG_WARN_RL(&self, "unsupported fields %d", (int)af->fields);
  } else if (af->n_slaves > BUNDLE_MAX_SLAVES) {
    VLOG_WARN_RL(&self, "too many slaves");
  } else if (af->algorithm != NX_BD_ALG_HRW &&
             af->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&self, "unsupported algorithm %d", (int)af->algorithm);
  } else if (pair != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&self, "unsupported slave type %" PRIu16, pair);
  } else {
    np = 0;
  }
  if (!is_all_zeros(map->zero, sizeof map->zero)) {
    VLOG_WARN_RL(&self, "reserved field is nonzero");
    np = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (dst) {
    af->dst.table_id = nxm_decode_ofs(map->ofs_nbits);
    af->dst.info = nxm_decode_n_bits(map->ofs_nbits);
    np = mf_vl_mff_mf_from_nxm_header(ntohl(map->dst), csum, &af->dst.field,
                                      maxcount);
    if (np) {
      return np;
    }
    if (af->dst.info < 16) {
      VLOG_WARN_RL(&self, "bundle_load action requires at least 16 bit "
                          "destination.");
      np = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (map->ofs_nbits || map->dst) {
      VLOG_WARN_RL(&self, "bundle action has nonzero reserved fields");
      np = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (quantum < af->n_slaves * sizeof(rowbytes)) {
    VLOG_WARN_RL(&self,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 dst ? "bundle_load" : "bundle", quantum,
                 af->n_slaves * sizeof(rowbytes), af->n_slaves);
    np = OFPERR_OFPBAC_BAD_LEN;
  } else {
    for (out_len = 0; out_len < af->n_slaves; out_len++) {
      ofp_port_t flush = u16_to_ofp(ntohs(((rowbytes *)(map + 1))[out_len]));
      ofpbuf_put(rows, &flush, sizeof flush);
      af = rows->header;
    }
  }
  ofpact_finish_BUNDLE(rows, &af);
  if (!np) {
    np = bundle_check(af, OFPP_MAX, NULL);
  }
  return np;
}