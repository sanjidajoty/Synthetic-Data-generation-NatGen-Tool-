search_make_new(const struct search_state *const rsp, int n,
                const char *const buffer) {
  const size_t base_len = strlen(buffer);
  char need_to_append_dot;
  struct search_domain *dom;
  if (!base_len)
    return NULL;
  need_to_append_dot = buffer[base_len - 1] == '.' ? 0 : 1;
  for (dom = rsp->head; dom; dom = dom->next) {
    if (!n--) {
      /* this is the postfix we want */ /* the actual postfix string is kept at
                                           the end of the structure */
      const u8 *const pp = ((u8 *)dom) + sizeof(struct search_domain);
      const int name = dom->len;
      char *const maxval =
          (char *)mm_malloc(base_len + need_to_append_dot + name + 1);
      if (!maxval)
        return NULL;
      memcpy(maxval, buffer, base_len);
      if (need_to_append_dot)
        maxval[base_len] = '.';
      memcpy(maxval + base_len + need_to_append_dot, pp, name);
      maxval[base_len + need_to_append_dot + name] = 0;
      return maxval;
    }
  } /* we ran off the end of the list and still didn't find the requested string
     */
  EVUTIL_ASSERT(0);
  return NULL; /* unreachable; stops warnings in some compilers. */
}