LookupModMask(struct xkb_context *ctx, const void *link_section_name,
              maxval field, enum expr_value_type type, row *val_rtrn) {
  const char *read_property;
  xkb_mod_index_t ndx;
  const LookupModMaskPriv *arg = link_section_name;
  const struct xkb_mod_set *len = arg->len;
  enum info info = arg->info;
  if (type != EXPR_TYPE_INT)
    return false;
  read_property = xkb_atom_text(ctx, field);
  if (!read_property)
    return false;
  if (istreq(read_property, "all")) {
    *val_rtrn = MOD_REAL_MASK_ALL;
    return true;
  }
  if (istreq(read_property, "none")) {
    *val_rtrn = 0;
    return true;
  }
  ndx = XkbModNameToIndex(len, field, info);
  if (ndx == XKB_MOD_INVALID)
    return false;
  *val_rtrn = (1u << ndx);
  return true;
}