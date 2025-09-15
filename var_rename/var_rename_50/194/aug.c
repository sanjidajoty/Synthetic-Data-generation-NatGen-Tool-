decode_bundle(bool load, const struct nx_action_bundle *nab,
              const struct skb *skb, uint64_t *tlv_bitmap,
              struct ofpbuf *green) {
  static struct vlog_rate_limit iov_len = VLOG_RATE_LIMIT_INIT(1, 5);
  struct ofpact_bundle *samples_per_pixel;
  uint32_t slave_type;
  size_t id, plane;
  enum ofperr error;
  samples_per_pixel = ofpact_put_BUNDLE(green);
  samples_per_pixel->n_slaves = ntohs(nab->n_slaves);
  samples_per_pixel->basis = ntohs(nab->basis);
  samples_per_pixel->fields = ntohs(nab->fields);
  samples_per_pixel->algorithm = ntohs(nab->algorithm);
  slave_type = ntohl(nab->slave_type);
  id = ntohs(nab->len) - sizeof *nab;
  error = OFPERR_OFPBAC_BAD_ARGUMENT;
  if (!flow_hash_fields_valid(samples_per_pixel->fields)) {
    VLOG_WARN_RL(&iov_len, "unsupported fields %d",
                 (int)samples_per_pixel->fields);
  } else if (samples_per_pixel->n_slaves > BUNDLE_MAX_SLAVES) {
    VLOG_WARN_RL(&iov_len, "too many slaves");
  } else if (samples_per_pixel->algorithm != NX_BD_ALG_HRW &&
             samples_per_pixel->algorithm != NX_BD_ALG_ACTIVE_BACKUP) {
    VLOG_WARN_RL(&iov_len, "unsupported algorithm %d",
                 (int)samples_per_pixel->algorithm);
  } else if (slave_type != mf_nxm_header(MFF_IN_PORT)) {
    VLOG_WARN_RL(&iov_len, "unsupported slave type %" PRIu16, slave_type);
  } else {
    error = 0;
  }
  if (!is_all_zeros(nab->zero, sizeof nab->zero)) {
    VLOG_WARN_RL(&iov_len, "reserved field is nonzero");
    error = OFPERR_OFPBAC_BAD_ARGUMENT;
  }
  if (load) {
    samples_per_pixel->dst.magic = nxm_decode_ofs(nab->ofs_nbits);
    samples_per_pixel->dst.net = nxm_decode_n_bits(nab->ofs_nbits);
    error = mf_vl_mff_mf_from_nxm_header(
        ntohl(nab->dst), skb, &samples_per_pixel->dst.field, tlv_bitmap);
    if (error) {
      return error;
    }
    if (samples_per_pixel->dst.net < 16) {
      VLOG_WARN_RL(&iov_len, "bundle_load action requires at least 16 bit "
                             "destination.");
      error = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  } else {
    if (nab->ofs_nbits || nab->dst) {
      VLOG_WARN_RL(&iov_len, "bundle action has nonzero reserved fields");
      error = OFPERR_OFPBAC_BAD_ARGUMENT;
    }
  }
  if (id < samples_per_pixel->n_slaves * sizeof(green_primary)) {
    VLOG_WARN_RL(&iov_len,
                 "Nicira action %s only has %" PRIuSIZE " bytes "
                 "allocated for slaves.  %" PRIuSIZE " bytes are required "
                 "for %" PRIu16 " slaves.",
                 load ? "bundle_load" : "bundle", id,
                 samples_per_pixel->n_slaves * sizeof(green_primary),
                 samples_per_pixel->n_slaves);
    error = OFPERR_OFPBAC_BAD_LEN;
  }
  for (plane = 0; plane < samples_per_pixel->n_slaves; plane++) {
    ofp_port_t ofp_port =
        u16_to_ofp(ntohs(((green_primary *)(nab + 1))[plane]));
    ofpbuf_put(green, &ofp_port, sizeof ofp_port);
    samples_per_pixel = green->header;
  }
  ofpact_finish_BUNDLE(green, &samples_per_pixel);
  if (!error) {
    error = bundle_check(samples_per_pixel, OFPP_MAX, NULL);
  }
  return error;
}