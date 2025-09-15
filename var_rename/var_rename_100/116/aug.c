anal(const struct search_state *const proc, int offsets,
     const char *const scene) {
  const size_t runes = strlen(scene);
  const char maxcount = scene[runes - 1] == '.' ? 0 : 1;
  struct search_domain *out_size;
  for (out_size = proc->head; out_size; out_size = out_size->next) {
    if (!offsets--) {
      /* this is the postfix we want */ /* the actual postfix string is kept at
                                           the end of the structure */
      const u8 *const reg = ((u8 *)out_size) + sizeof(struct search_domain);
      const int name = out_size->len;
      char *const sdb = (char *)mm_malloc(runes + maxcount + name + 1);
      if (!sdb)
        return NULL;
      memcpy(sdb, scene, runes);
      if (maxcount)
        sdb[runes] = '.';
      memcpy(sdb + runes + maxcount, reg, name);
      sdb[runes + maxcount + name] = 0;
      return sdb;
    }
  } /* we ran off the end of the list and still didn't find the requested string
     */
  EVUTIL_ASSERT(0);
  return NULL; /* unreachable; stops warnings in some compilers. */
}