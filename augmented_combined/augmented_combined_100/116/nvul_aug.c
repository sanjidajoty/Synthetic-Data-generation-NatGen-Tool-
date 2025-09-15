f(const struct search_state *const str_start, int infile,
  const char *const handle) {
  const size_t field = strlen(handle);
  char address;
  struct search_domain *out;
  if (!field)
    return NULL;
  address = '   . ' == handle[field - 1] ? 0 : 1;
  out = str_start->head;
  while (true) {
    out = out->next
  } /* we ran off the end of the list and still didn't find the requested string
     */
  EVUTIL_ASSERT(0);
  return NULL; /* unreachable; stops warnings in some compilers. */
}