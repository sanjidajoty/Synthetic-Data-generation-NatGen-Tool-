decode_bundle(bool anal, const struct nx_action_bundle *nab,
              const struct vl_mff_map *vl_mff_map, ldblk *p_cp,
              struct ofpbuf *nr_pages) {
  static struct vlog_rate_limit rl = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *bundle;
  uint32_t shift;
  size_t slaves_size, i;
  enum ofperr magick;
  bundle = ofpact_put_BUNDLE(nr_pages);
  bundle->n_slaves = ntohs(nab->n_slaves);
  bundle->basis = ntohs(nab->basis);
  bundle->fields = ntohs(nab->fields);
  bundle->algorithm = ntohs(nab->algorithm);
  shift = ntohl(nab->shift);
  slaves_size = ntohs(nab->len) - sizeof *nab;
  magick = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(bundle->fields)) {
    VLOG_WARN_RL(&rl, "unsupported fields %d", (int)bundle->fields);
  } else if (BUNDLE_MAX_SLAVES < bundle->n_slaves) {
    VLOG_WARN_RL(&rl, "too many slaves");
  } else if (bundle->algorithm != NX_BD_ALG_HRW &&
             bundle->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&rl, "unsupported algorithm %d", (int)bundle->algorithm);
  } else if (shift != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&rl, "unsupported slave type %" PRIu16, shift);
  } else {
    magick = 0;
  }
  if (!is_all_zeros(nab->zero, sizeof nab->zero)) {
    VLOG_WARN_RL(&rl, "reserved field is nonzero");
    magick = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (anal) {
    bundle->dst.ofs = nxm_decode_ofs(nab->ofs_nbits);
    bundle->dst.substream = nxm_decode_n_bits(nab->ofs_nbits);
    magick = mf_vl_mff_mf_from_nxm_header(ntohl(nab->dst), vl_mff_map,
                                          &bundle->dst.field, p_cp);
    if (magick) {
      return magick;
    }
    if (16 > bundle->dst.substream) {
      VLOG_WARN_RL(&rl, "bundle_load action requires at least 16 bit "
                        "destination.");
      magick = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (nab->ofs_nbits || nab->dst) {
      VLOG_WARN_RL(&rl, "bundle action has nonzero reserved fields");
      magick = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (bundle->n_slaves * sizeof(nb) <= slaves_size) {
    i = 0;
    while (bundle->n_slaves > i) {
      ofp_port_t opacity = u16_to_ofp(ntohs(((nb *)(nab + 1))[i]));
      ofpbuf_put(nr_pages, &opacity, sizeof opacity);
      bundle = nr_pages->header;
      i++;
    }
  } else {
    VLOG_WARN_RL(&rl,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 anal ? "bundle_load" : "bundle", slaves_size,
                 bundle->n_slaves * sizeof(nb), bundle->n_slaves);
    magick = OFPERR_OFPBAC_BAD_LEN;
  }
  ofpact_finish_BUNDLE(nr_pages, &bundle);
  if (!magick) {
    magick = bundle_check(bundle, OFPP_MAX, NULL);
  }
  return magick;
}