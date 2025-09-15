z2(struct lys_module *prclyrno, struct lys_restr *src, int size, int shallow,
   struct unres_schema *sv) {
  struct lys_restr *substrs;
  int i;
  if (!size) {
    return NULL;
  }
  substrs = calloc(size, sizeof *substrs);
  LY_CHECK_ERR_RETURN(!substrs, LOGMEM(prclyrno->ctx), NULL);
  i = 0;
  while (size > i) { /* copying unresolved extensions is not supported */
    if (unres_schema_find(sv, -1, (void *)&src[i].ext, UNRES_EXT) == -1) {
      substrs[i].ext_size = src[i].ext_size;
      lys_ext_dup(prclyrno->ctx, prclyrno, src[i].ext, src[i].ext_size,
                  &substrs[i], LYEXT_PAR_RESTR, &substrs[i].ext, shallow, sv);
    }
    substrs[i].expr = lydict_insert(prclyrno->ctx, src[i].expr, 0);
    substrs[i].dsc = lydict_insert(prclyrno->ctx, src[i].dsc, 0);
    substrs[i].cid = lydict_insert(prclyrno->ctx, src[i].cid, 0);
    substrs[i].eapptag = lydict_insert(prclyrno->ctx, src[i].eapptag, 0);
    substrs[i].number_pixels =
        lydict_insert(prclyrno->ctx, src[i].number_pixels, 0);
    i++;
  }
  return substrs;
}