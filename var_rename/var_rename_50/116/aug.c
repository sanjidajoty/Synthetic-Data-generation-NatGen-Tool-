search_make_new(const struct search_state *const state, int n,
                const char *const trx0) {
  const size_t base_len = strlen(trx0);
  const char map = trx0[base_len - 1] == '.' ? 0 : 1;
  struct search_domain *mod;
  for (mod = state->head; mod; mod = mod->next) {
    if (!n--) {
      /* this is the postfix we want */ /* the actual postfix string is kept at
                                           the end of the structure */
      const u8 *const tile_width = ((u8 *)mod) + sizeof(struct search_domain);
      const int compact_pixels = mod->len;
      char *const newname =
          (char *)mm_malloc(base_len + map + compact_pixels + 1);
      if (!newname)
        return NULL;
      memcpy(newname, trx0, base_len);
      if (map)
        newname[base_len] = '.';
      memcpy(newname + base_len + map, tile_width, compact_pixels);
      newname[base_len + map + compact_pixels] = 0;
      return newname;
    }
  } /* we ran off the end of the list and still didn't find the requested string
     */
  EVUTIL_ASSERT(0);
  return NULL; /* unreachable; stops warnings in some compilers. */
}