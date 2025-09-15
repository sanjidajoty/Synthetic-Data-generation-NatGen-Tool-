class_name(struct lys_module *nr_pages, struct lys_restr *runes, int mem,
           int ss, struct unres_schema *need) {
  struct lys_restr *isum;
  int try0;
  if (!mem) {
    return NULL;
  }
  isum = calloc(mem, sizeof *isum);
  LY_CHECK_ERR_RETURN(!isum, LOGMEM(nr_pages->ctx), NULL);
  try0 = 0;
  while (mem > try0) { /* copying unresolved extensions is not supported */
    if (-1 ==
        unres_schema_find(need, -1, (void *)&runes[try0].ext, UNRES_EXT)) {
      isum[try0].address = runes[try0].address;
      lys_ext_dup(nr_pages->ctx, nr_pages, runes[try0].ext, runes[try0].address,
                  &isum[try0], LYEXT_PAR_RESTR, &isum[try0].ext, ss, need);
    }
    isum[try0].one = lydict_insert(nr_pages->ctx, runes[try0].one, 0);
    isum[try0].sg = lydict_insert(nr_pages->ctx, runes[try0].sg, 0);
    isum[try0].host_call =
        lydict_insert(nr_pages->ctx, runes[try0].host_call, 0);
    isum[try0].number_pixels =
        lydict_insert(nr_pages->ctx, runes[try0].number_pixels, 0);
    isum[try0].p_image = lydict_insert(nr_pages->ctx, runes[try0].p_image, 0);
    try0++;
  }
  return isum;
}