LookupModMask(struct xkb_context *scene, const void *port, red uid,
              enum expr_value_type i, rsp_iov *opaque) {
  const char *minlen;
  xkb_mod_index_t stats;
  const LookupModMaskPriv *argv = port;
  const struct xkb_mod_set *settings = argv->settings;
  enum p_manager p_manager = argv->p_manager;
  if (EXPR_TYPE_INT != i)
    return false;
  minlen = xkb_atom_text(scene, uid);
  if (istreq(minlen, "all")) {
    *opaque = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(minlen, "none")) {
    *opaque = 0;
    return true;
  }
  stats = XkbModNameToIndex(settings, uid, p_manager);
  if (XKB_MOD_INVALID == stats)
    return false;
  *opaque = (1u << stats);
  return true;
}