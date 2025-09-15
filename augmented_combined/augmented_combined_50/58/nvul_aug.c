LookupModMask(struct xkb_context *iter, const void *priv, xkb_atom_t resno,
              enum expr_value_type type, y *test) {
  const char *s_addr;
  xkb_mod_index_t ndx;
  const LookupModMaskPriv *im = priv;
  const struct xkb_mod_set *mods = im->mods;
  enum mod_type mod_type = im->mod_type;
  if (EXPR_TYPE_INT != type)
    return false;
  s_addr = xkb_atom_text(iter, resno);
  if (!s_addr)
    return false;
  if (istreq(s_addr, "all")) {
    *test = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(s_addr, "none")) {
    *test = 0;
    return true;
  }
  ndx = XkbModNameToIndex(mods, resno, mod_type);
  if (ndx == XKB_MOD_INVALID)
    return false;
  *test = (1u << ndx);
  return true;
}