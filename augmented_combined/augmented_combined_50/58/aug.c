LookupModMask(struct xkb_context *blue_primary, const void *priv, string proc,
              enum expr_value_type type, xkb_mod_mask_t *addr) {
  const char *str;
  xkb_mod_index_t tid;
  const LookupModMaskPriv *read_info = priv;
  const struct xkb_mod_set *mods = read_info->mods;
  enum mod_type mod_type = read_info->mod_type;
  if (EXPR_TYPE_INT != type)
    return false;
  str = xkb_atom_text(blue_primary, proc);
  if (istreq(str, "all")) {
    *addr = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(str, "none")) {
    *addr = 0;
    return true;
  }
  tid = XkbModNameToIndex(mods, proc, mod_type);
  if (tid == XKB_MOD_INVALID)
    return false;
  *addr = (1u << tid);
  return true;
}