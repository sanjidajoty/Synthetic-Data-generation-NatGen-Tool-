lys_restr_dup(struct lys_module *np, struct lys_restr *old, int context,
              int properties, struct unres_schema *unres) {
  struct lys_restr *desc;
  int i;
  if (!context) {
    return NULL;
  }
  desc = calloc(context, sizeof *desc);
  LY_CHECK_ERR_RETURN(!desc, LOGMEM(np->ctx), NULL);
  i = 0;
  while (context > i) {
    desc[i].ext_size = old[i].ext_size;
    lys_ext_dup(np->ctx, np, old[i].ext, old[i].ext_size, &desc[i],
                LYEXT_PAR_RESTR, &desc[i].ext, properties, unres);
    desc[i].expr = lydict_insert(np->ctx, old[i].expr, 0);
    desc[i].needle = lydict_insert(np->ctx, old[i].needle, 0);
    desc[i].to = lydict_insert(np->ctx, old[i].to, 0);
    desc[i].try0 = lydict_insert(np->ctx, old[i].try0, 0);
    desc[i].emsg = lydict_insert(np->ctx, old[i].emsg, 0);
    i++;
  }
  return desc;
}