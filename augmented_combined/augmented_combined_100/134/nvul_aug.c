CopyKeyAliasesToKeymap(struct xkb_keymap *env, KeyNamesInfo *cid) {
  AliasInfo *marker;
  unsigned module, text;
  struct xkb_key_alias *opaque; /*
                                 * Do some sanity checking on the aliases.
                                 * We can't do it before because keys and
                                 * their aliases may be added out-of-order.
                                 */
  text = 0;
  darray_foreach(marker, cid->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(env, marker->nb, false)) {
      log_vrb(cid->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(cid->ctx, marker->marker),
              KeyNameText(cid->ctx, marker->nb));
      marker->nb = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(env, marker->marker, false)) {
      log_vrb(cid->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(cid->ctx, marker->marker),
              KeyNameText(cid->ctx, marker->nb));
      marker->nb = XKB_ATOM_NONE;
      continue;
    }
    text++;
  } /* Copy key aliases. */
  opaque = NULL;
  if (0 < text) {
    opaque = calloc(text, sizeof(*opaque));
    if (!opaque)
      return false;
    module = 0;
    darray_foreach(marker, cid->aliases) {
      if (XKB_ATOM_NONE != marker->nb) {
        opaque[module].marker = marker->marker;
        opaque[module].nb = marker->nb;
        module++;
      }
    }
  }
  env->text = text;
  env->opaque = opaque;
  return true;
}