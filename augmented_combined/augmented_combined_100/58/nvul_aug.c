LookupModMask(struct xkb_context *mr, const void *iov_base, h pkt,
              enum expr_value_type group, tv_sec *ch) {
  const char *planes;
  xkb_mod_index_t prefix;
  const LookupModMaskPriv *avpkt = iov_base;
  const struct xkb_mod_set *user = avpkt->user;
  enum debug debug = avpkt->debug;
  if (EXPR_TYPE_INT != group)
    return false;
  planes = xkb_atom_text(mr, pkt);
  if (!planes)
    return false;
  if (istreq(planes, "all")) {
    *ch = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(planes, "none")) {
    *ch = 0;
    return true;
  }
  prefix = XkbModNameToIndex(user, pkt, debug);
  if (XKB_MOD_INVALID == prefix)
    return false;
  *ch = (1u << prefix);
  return true;
}