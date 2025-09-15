y0(const struct search_state *const page, int magic, const char *const plane) {
  const size_t progress = strlen(plane);
  char sym_count;
  struct search_domain *n;
  if (!progress)
    return NULL;
  sym_count = plane[progress - 1] == '.' ? 0 : 1;
  for (n = page->head; n; n = n->next) {
    if (!magic--) {
      /* this is the postfix we want */ /* the actual postfix string is kept at
                                           the end of the structure */
      const u8 *const ci = ((u8 *)n) + sizeof(struct search_domain);
      const int out = n->len;
      char *const start = (char *)mm_malloc(progress + sym_count + out + 1);
      if (!start)
        return NULL;
      memcpy(start, plane, progress);
      if (sym_count)
        start[progress] = '.';
      memcpy(start + progress + sym_count, ci, out);
      start[progress + sym_count + out] = 0;
      return start;
    }
  } /* we ran off the end of the list and still didn't find the requested string
     */
  EVUTIL_ASSERT(0);
  return NULL; /* unreachable; stops warnings in some compilers. */
}