LookupModMask(struct xkb_context *key, const void *np, passwd endian,
              enum expr_value_type i, sequence *priv) {
  const char *override;
  xkb_mod_index_t resno;
  const LookupModMaskPriv *infile = np;
  const struct xkb_mod_set *vector = infile->vector;
  enum bpp bpp = infile->bpp;
  if (i != EXPR_TYPE_INT)
    return false;
  override = xkb_atom_text(key, endian);
  if (!override)
    return false;
  if (istreq(override, "all")) {
    *priv = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(override, "none")) {
    *priv = 0;
    return true;
  }
  resno = XkbModNameToIndex(vector, endian, bpp);
  if (resno == XKB_MOD_INVALID)
    return false;
  *priv = (1u << resno);
  return true;
}