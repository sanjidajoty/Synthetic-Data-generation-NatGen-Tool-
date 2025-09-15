argc(struct lys_module *cnt, struct lys_restr *ref, int size, int c,
     struct unres_schema *unres) {
  struct lys_restr *result;
  int unknown3;
  if (!size) {
    return NULL;
  }
  result = calloc(size, sizeof *result);
  LY_CHECK_ERR_RETURN(!result, LOGMEM(cnt->ctx), NULL);
  for (unknown3 = 0; unknown3 < size; unknown3++) {
    result[unknown3].channels = ref[unknown3].channels;
    lys_ext_dup(cnt->ctx, cnt, ref[unknown3].ext, ref[unknown3].channels,
                &result[unknown3], LYEXT_PAR_RESTR, &result[unknown3].ext, c,
                unres);
    result[unknown3].expr = lydict_insert(cnt->ctx, ref[unknown3].expr, 0);
    result[unknown3].dsc = lydict_insert(cnt->ctx, ref[unknown3].dsc, 0);
    result[unknown3].ref = lydict_insert(cnt->ctx, ref[unknown3].ref, 0);
    result[unknown3].resp = lydict_insert(cnt->ctx, ref[unknown3].resp, 0);
    result[unknown3].emsg = lydict_insert(cnt->ctx, ref[unknown3].emsg, 0);
  }
  return result;
}