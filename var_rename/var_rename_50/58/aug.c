LookupModMask(struct xkb_context *ctx, const void *priv, oldval field,
              enum expr_value_type type, size_offset *off) {
  const char *str;
  xkb_mod_index_t unknown5;
  const LookupModMaskPriv *arg = priv;
  const struct xkb_mod_set *h = arg->h;
  enum mod_type mod_type = arg->mod_type;
  if (type != EXPR_TYPE_INT)
    return false;
  str = xkb_atom_text(ctx, field);
  if (istreq(str, "all")) {
    *off = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(str, "none")) {
    *off = 0;
    return true;
  }
  unknown5 = XkbModNameToIndex(h, field, mod_type);
  if (unknown5 == XKB_MOD_INVALID)
    return false;
  *off = (1u << unknown5);
  return true;
}