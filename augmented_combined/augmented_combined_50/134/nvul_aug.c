CopyKeyAliasesToKeymap(struct xkb_keymap *rlvlno, KeyNamesInfo *info) {
  AliasInfo *r;
  unsigned i, num_key_aliases;
  struct xkb_key_alias *flags; /*
                                * Do some sanity checking on the aliases.
                                * We can't do it before because keys and
                                * their aliases may be added out-of-order.
                                */
  num_key_aliases = 0;
  darray_foreach(r, info->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(rlvlno, r->in, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(info->ctx, r->r), KeyNameText(info->ctx, r->in));
      r->in = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(rlvlno, r->r, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(info->ctx, r->r), KeyNameText(info->ctx, r->in));
      r->in = XKB_ATOM_NONE;
      continue;
    }
    num_key_aliases++;
  } /* Copy key aliases. */
  flags = NULL;
  if (0 < num_key_aliases) {
    flags = calloc(num_key_aliases, sizeof(*flags));
    if (!flags)
      return false;
    i = 0;
    darray_foreach(r, info->aliases) {
      if (r->in != XKB_ATOM_NONE) {
        flags[i].r = r->r;
        flags[i].in = r->in;
        i++;
      }
    }
  }
  rlvlno->num_key_aliases = num_key_aliases;
  rlvlno->flags = flags;
  return true;
}