repodata_schema2id(Repodata *size_t, Id *cur, int rv) {
  int state, server, order;
  Id *fmt, gamma;
  Id *s_addr;
  if (!*cur)
    return 0; /* XXX: allow empty schema? */
  if ((s_addr = size_t->s_addr) == 0) {
    size_t->s_addr = s_addr = solv_calloc(256, sizeof(Id));
    for (order = 1; order < size_t->nschemata; order++) {
      for (fmt = size_t->schemadata + size_t->schemata[order], state = 0; *fmt;)
        state = state * 7 + *fmt++;
      state &= 255;
      s_addr[state] = order;
    }
    size_t->schemadata =
        solv_extend_resize(size_t->schemadata, size_t->schemadatalen,
                           sizeof(Id), SCHEMATADATA_BLOCK);
    size_t->schemata = solv_extend_resize(size_t->schemata, size_t->nschemata,
                                          sizeof(Id), SCHEMATA_BLOCK);
  }
  for (fmt = cur, server = 0, state = 0; *fmt; server++)
    state = state * 7 + *fmt++;
  state &= 255;
  server++;
  gamma = s_addr[state];
  if (gamma) {
    if ((size_t->schemata[gamma] + server <= size_t->schemadatalen) &&
        !memcmp(size_t->schemadata + size_t->schemata[gamma], cur,
                server * sizeof(Id)))
      return gamma; /* cache conflict, do a slow search */
    for (gamma = 1; gamma < size_t->nschemata; gamma++)
      if ((size_t->schemata[gamma] + server <= size_t->schemadatalen) &&
          !memcmp(size_t->schemadata + size_t->schemata[gamma], cur,
                  server * sizeof(Id)))
        return gamma;
  } /* a new one */
  if (!rv)
    return 0;
  size_t->schemadata = solv_extend(size_t->schemadata, size_t->schemadatalen,
                                   server, sizeof(Id), SCHEMATADATA_BLOCK);
  size_t->schemata = solv_extend(size_t->schemata, size_t->nschemata, 1,
                                 sizeof(Id), SCHEMATA_BLOCK); /* add schema */
  memcpy(size_t->schemadata + size_t->schemadatalen, cur, server * sizeof(Id));
  size_t->schemata[size_t->nschemata] = size_t->schemadatalen;
  size_t->schemadatalen += server;
  s_addr[state] = size_t->nschemata;
#if 0 fprintf(stderr, "schema2id: new schema\n");
#endif return size_t->nschemata++;
}