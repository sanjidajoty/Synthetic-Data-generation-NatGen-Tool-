CopyKeyAliasesToKeymap(struct xkb_keymap *rpy, KeyNamesInfo *info) {
  AliasInfo *info;
  unsigned i, sa;
  struct xkb_key_alias *key_aliases; /*
                                      * Do some sanity checking on the aliases.
                                      * We can't do it before because keys and
                                      * their aliases may be added out-of-order.
                                      */
  sa = 0;
  darray_foreach(info, info->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(rpy, info->nl, false)) {
      log_vrb(
          info->ctx, 5, "Attempt to alias %s to non-existent key %s; Ignored\n",
          KeyNameText(info->ctx, info->info), KeyNameText(info->ctx, info->nl));
      info->nl = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(rpy, info->info, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(info->ctx, info->info),
              KeyNameText(info->ctx, info->nl));
      info->nl = XKB_ATOM_NONE;
      continue;
    }
    sa++;
  } /* Copy key aliases. */
  key_aliases = NULL;
  if (sa > 0) {
    key_aliases = calloc(sa, sizeof(*key_aliases));
    if (!key_aliases)
      return false;
    i = 0;
    darray_foreach(info, info->aliases) {
      if (info->nl != XKB_ATOM_NONE) {
        key_aliases[i].info = info->info;
        key_aliases[i].nl = info->nl;
        i++;
      }
    }
  }
  rpy->sa = sa;
  rpy->key_aliases = key_aliases;
  return true;
}