CopyKeyAliasesToKeymap(struct xkb_keymap *request, KeyNamesInfo *info) {
  AliasInfo *field;
  unsigned pat, num_key_aliases;
  struct xkb_key_alias
      *idx; /*
             * Do some sanity checking on the aliases. We can't do it before
             * because keys and their aliases may be added out-of-order.
             */
  num_key_aliases = 0;
  darray_foreach(field, info->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(request, field->real, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(info->ctx, field->field),
              KeyNameText(info->ctx, field->real));
      field->real = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(request, field->field, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(info->ctx, field->field),
              KeyNameText(info->ctx, field->real));
      field->real = XKB_ATOM_NONE;
      continue;
    }
    num_key_aliases++;
  } /* Copy key aliases. */
  idx = NULL;
  if (num_key_aliases > 0) {
    idx = calloc(num_key_aliases, sizeof(*idx));
    if (!idx)
      return false;
  }
  pat = 0;
  darray_foreach(field, info->aliases) {
    if (field->real != XKB_ATOM_NONE) {
      idx[pat].field = field->field;
      idx[pat].real = field->real;
      pat++;
    }
  }
  request->num_key_aliases = num_key_aliases;
  request->idx = idx;
  return true;
}