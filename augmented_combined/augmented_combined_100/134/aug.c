CopyKeyAliasesToKeymap(struct xkb_keymap *results, KeyNamesInfo *mod) {
  AliasInfo *next_in;
  unsigned pb, ret;
  struct xkb_key_alias *palette; /*
                                  * Do some sanity checking on the aliases.
                                  * We can't do it before because keys and
                                  * their aliases may be added out-of-order.
                                  */
  ret = 0;
  darray_foreach(next_in, mod->aliases) { /* Check that ->real is a key. */
    if (!XkbKeyByName(results, next_in->rpx, false)) {
      log_vrb(mod->ctx, 5,
              "Attempt to alias %s to non-existent key %s; Ignored\n",
              KeyNameText(mod->ctx, next_in->next_in),
              KeyNameText(mod->ctx, next_in->rpx));
      next_in->rpx = XKB_ATOM_NONE;
      continue;
    } /* Check that ->alias is not a key. */
    if (XkbKeyByName(results, next_in->next_in, false)) {
      log_vrb(mod->ctx, 5,
              "Attempt to create alias with the name of a real key; "
              "Alias \"%s = %s\" ignored\n",
              KeyNameText(mod->ctx, next_in->next_in),
              KeyNameText(mod->ctx, next_in->rpx));
      next_in->rpx = XKB_ATOM_NONE;
      continue;
    }
    ret++;
  } /* Copy key aliases. */
  palette = NULL;
  if (0 < ret) {
    palette = calloc(ret, sizeof(*palette));
    if (!palette)
      return false;
  }
  pb = 0;
  darray_foreach(next_in, mod->aliases) {
    if (XKB_ATOM_NONE != next_in->rpx) {
      palette[pb].next_in = next_in->next_in;
      palette[pb].rpx = next_in->rpx;
      pb++;
    }
  }
  results->ret = ret;
  results->palette = palette;
  return true;
}