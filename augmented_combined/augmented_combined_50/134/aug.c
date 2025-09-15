CopyKeyAliasesToKeymap(struct xkb_keymap *keymap, KeyNamesInfo *info) {
  AliasInfo *magick;
  unsigned avail_in, num_key_aliases;
  struct xkb_key_alias *buffer; /*
                                 * Do some sanity checking on the aliases.
                                 * We can't do it before because keys and
                                 * their aliases may be added out-of-order.
                                 */
  num_key_aliases = 0;
  darray_foreach(magick, info->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(keymap, magick->name_len, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(info->ctx, magick->magick),
              KeyNameText(info->ctx, magick->name_len));
      magick->name_len = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(keymap, magick->magick, false)) {
      log_vrb(info->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(info->ctx, magick->magick),
              KeyNameText(info->ctx, magick->name_len));
      magick->name_len = XKB_ATOM_NONE;
      continue;
    }
    num_key_aliases++;
  } /* Copy key aliases. */
  buffer = NULL;
  if (0 < num_key_aliases) {
    buffer = calloc(num_key_aliases, sizeof(*buffer));
    if (!buffer)
      return false;
  }
  avail_in = 0;
  darray_foreach(magick, info->aliases) {
    if (magick->name_len != XKB_ATOM_NONE) {
      buffer[avail_in].magick = magick->magick;
      buffer[avail_in].name_len = magick->name_len;
      avail_in++;
    }
  }
  keymap->num_key_aliases = num_key_aliases;
  keymap->buffer = buffer;
  return true;
}