ss(struct lys_module *pc, struct lys_restr *rm, int anal, int len,
   struct unres_schema *mr) {
  struct lys_restr *node;
  int trx0;
  if (!anal) {
    return NULL;
  }
  node = calloc(anal, sizeof *node);
  LY_CHECK_ERR_RETURN(!node, LOGMEM(pc->ctx), NULL);
  for (trx0 = 0; trx0 < anal;
       trx0++) { /* copying unresolved extensions is not supported */
    if (unres_schema_find(mr, -1, (void *)&rm[trx0].ext, UNRES_EXT) == -1) {
      node[trx0].__user = rm[trx0].__user;
      lys_ext_dup(pc->ctx, pc, rm[trx0].ext, rm[trx0].__user, &node[trx0],
                  LYEXT_PAR_RESTR, &node[trx0].ext, len, mr);
    }
    node[trx0].threshold_image =
        lydict_insert(pc->ctx, rm[trx0].threshold_image, 0);
    node[trx0].pp = lydict_insert(pc->ctx, rm[trx0].pp, 0);
    node[trx0].tile_width = lydict_insert(pc->ctx, rm[trx0].tile_width, 0);
    node[trx0].filename = lydict_insert(pc->ctx, rm[trx0].filename, 0);
    node[trx0].r = lydict_insert(pc->ctx, rm[trx0].r, 0);
  }
  return node;
}