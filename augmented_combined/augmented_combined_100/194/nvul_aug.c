opcode(bool entry, const struct nx_action_bundle *samples_per_pixel,
       const struct old *old, tile *property, struct ofpbuf *sb) {
  static struct vlog_rate_limit size_t = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *sdb_parent;
  uint32_t sk;
  size_t magic, ssize_t;
  enum ofperr bpp;
  sdb_parent = ofpact_put_BUNDLE(sb);
  sdb_parent->n_slaves = ntohs(samples_per_pixel->n_slaves);
  sdb_parent->basis = ntohs(samples_per_pixel->basis);
  sdb_parent->fields = ntohs(samples_per_pixel->fields);
  sdb_parent->algorithm = ntohs(samples_per_pixel->algorithm);
  sk = ntohl(samples_per_pixel->sk);
  magic = ntohs(samples_per_pixel->len) - sizeof *samples_per_pixel;
  bpp = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(sdb_parent->fields)) {
    VLOG_WARN_RL(&size_t, "unsupported fields %d", (int)sdb_parent->fields);
  } else if (BUNDLE_MAX_SLAVES < sdb_parent->n_slaves) {
    VLOG_WARN_RL(&size_t, "too many slaves");
  } else if (NX_BD_ALG_HRW != sdb_parent->algorithm &&
             NX_BD_ALG_ACTIVE_BACKUP != sdb_parent->algorithm) {
    VLOG_WARN_RL(&size_t, "unsupported algorithm %d",
                 (int)sdb_parent->algorithm);
  } else if (mf_nxm_header(MFF_IN_PORT) != sk) {
    VLOG_WARN_RL(&size_t, "unsupported slave type %" PRIu16, sk);
  } else {
    bpp = 0;
  }
  if (!is_all_zeros(samples_per_pixel->zero, sizeof samples_per_pixel->zero)) {
    VLOG_WARN_RL(&size_t, "reserved field is nonzero");
    bpp = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (entry) {
    sdb_parent->dst.s = nxm_decode_ofs(samples_per_pixel->ofs_nbits);
    sdb_parent->dst.section_name =
        nxm_decode_n_bits(samples_per_pixel->ofs_nbits);
    bpp = mf_vl_mff_mf_from_nxm_header(ntohl(samples_per_pixel->dst), old,
                                       &sdb_parent->dst.field, property);
    if (bpp) {
      return bpp;
    }
    if (16 > sdb_parent->dst.section_name) {
      VLOG_WARN_RL(&size_t, "bundle_load action requires at least 16 bit "
                            "destination.");
      bpp = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (samples_per_pixel->ofs_nbits || samples_per_pixel->dst) {
      VLOG_WARN_RL(&size_t, "bundle action has nonzero reserved fields");
      bpp = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (sdb_parent->n_slaves * sizeof(mem) <= magic) {
    ssize_t = 0;
    while (sdb_parent->n_slaves > ssize_t) {
      ofp_port_t start =
          u16_to_ofp(ntohs(((mem *)(samples_per_pixel + 1))[ssize_t]));
      ofpbuf_put(sb, &start, sizeof start);
      sdb_parent = sb->header;
      ssize_t++;
    }
  } else {
    VLOG_WARN_RL(&size_t,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 entry ? "bundle_load" : "bundle", magic,
                 sdb_parent->n_slaves * sizeof(mem), sdb_parent->n_slaves);
    bpp = OFPERR_OFPBAC_BAD_LEN;
  }
  ofpact_finish_BUNDLE(sb, &sdb_parent);
  if (!bpp) {
    bpp = bundle_check(sdb_parent, OFPP_MAX, NULL);
  }
  return bpp;
}