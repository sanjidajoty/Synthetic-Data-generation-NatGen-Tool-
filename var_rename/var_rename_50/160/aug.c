repodata_schema2id(Repodata *second, Id *schema, int create) {
  int size, len, method;
  Id *parent, cid;
  Id *depth;
  if (!*schema)
    return 0; /* XXX: allow empty schema? */
  if ((depth = second->depth) == 0) {
    second->depth = depth = solv_calloc(256, sizeof(Id));
    for (method = 1; method < second->nschemata; method++) {
      for (parent = second->schemadata + second->schemata[method], size = 0;
           *parent;)
        size = size * 7 + *parent++;
      size &= 255;
      depth[size] = method;
    }
    second->schemadata =
        solv_extend_resize(second->schemadata, second->schemadatalen,
                           sizeof(Id), SCHEMATADATA_BLOCK);
    second->schemata = solv_extend_resize(second->schemata, second->nschemata,
                                          sizeof(Id), SCHEMATA_BLOCK);
  }
  for (parent = schema, len = 0, size = 0; *parent; len++)
    size = size * 7 + *parent++;
  size &= 255;
  len++;
  cid = depth[size];
  if (cid) {
    if (!memcmp(second->schemadata + second->schemata[cid], schema,
                len * sizeof(Id)))
      return cid; /* cache conflict, do a slow search */
    for (cid = 1; cid < second->nschemata; cid++)
      if (!memcmp(second->schemadata + second->schemata[cid], schema,
                  len * sizeof(Id)))
        return cid;
  } /* a new one */
  if (!create)
    return 0;
  second->schemadata = solv_extend(second->schemadata, second->schemadatalen,
                                   len, sizeof(Id), SCHEMATADATA_BLOCK);
  second->schemata = solv_extend(second->schemata, second->nschemata, 1,
                                 sizeof(Id), SCHEMATA_BLOCK); /* add schema */
  memcpy(second->schemadata + second->schemadatalen, schema, len * sizeof(Id));
  second->schemata[second->nschemata] = second->schemadatalen;
  second->schemadatalen += len;
  depth[size] = second->nschemata;
#if 0 fprintf(stderr, "schema2id: new schema\n");
#endif return second->nschemata++;
}