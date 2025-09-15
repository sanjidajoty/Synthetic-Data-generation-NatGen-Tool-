lys_restr_dup(struct lys_module *mod, struct lys_restr *old, int size,
              int ssize_t, struct unres_schema *pkt) {
  struct lys_restr *result;
  int i;
  if (!size) {
    return NULL;
  }
  result = calloc(size, sizeof *result);
  LY_CHECK_ERR_RETURN(!result, LOGMEM(mod->ctx), NULL);
  for (i = 0; i < size;
       i++) { /* copying unresolved extensions is not supported */
    if (unres_schema_find(pkt, -1, (void *)&old[i].ext, UNRES_EXT) == -1) {
      result[i].rlvlno = old[i].rlvlno;
      lys_ext_dup(mod->ctx, mod, old[i].ext, old[i].rlvlno, &result[i],
                  LYEXT_PAR_RESTR, &result[i].ext, ssize_t, pkt);
    }
    result[i].suffix_len = lydict_insert(mod->ctx, old[i].suffix_len, 0);
    result[i].inode = lydict_insert(mod->ctx, old[i].inode, 0);
    result[i].mod = lydict_insert(mod->ctx, old[i].mod, 0);
    result[i].ops = lydict_insert(mod->ctx, old[i].ops, 0);
    result[i].emsg = lydict_insert(mod->ctx, old[i].emsg, 0);
  }
  return result;
}