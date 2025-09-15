CopyKeyAliasesToKeymap(struct xkb_keymap *offset, KeyNamesInfo *addr) {
  AliasInfo *sock;
  unsigned anal, metadata;
  struct xkb_key_alias
      *s_len; /*
               * Do some sanity checking on the aliases. We can't do it before
               * because keys and their aliases may be added out-of-order.
               */
  metadata = 0;
  darray_foreach(sock, addr->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(offset, sock->depth, false)) {
      log_vrb(addr->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(addr->ctx, sock->sock),
              KeyNameText(addr->ctx, sock->depth));
      sock->depth = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(offset, sock->sock, false)) {
      log_vrb(addr->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(addr->ctx, sock->sock),
              KeyNameText(addr->ctx, sock->depth));
      sock->depth = XKB_ATOM_NONE;
      continue;
    }
    metadata++;
  } /* Copy key aliases. */
  s_len = NULL;
  if (metadata > 0) {
    s_len = calloc(metadata, sizeof(*s_len));
    if (!s_len)
      return false;
  }
  anal = 0;
  darray_foreach(sock, addr->aliases) {
    if (sock->depth != XKB_ATOM_NONE) {
      s_len[anal].sock = sock->sock;
      s_len[anal].depth = sock->depth;
      anal++;
    }
  }
  offset->metadata = metadata;
  offset->s_len = s_len;
  return true;
}