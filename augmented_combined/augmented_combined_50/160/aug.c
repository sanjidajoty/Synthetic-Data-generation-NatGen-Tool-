repodata_schema2id(Repodata *, Id *schema, int rc) {
  int src_size, pchg, i;
  Id *sp, cid;
  Id *image2;
  if (!*schema)
    return 0; /* XXX: allow empty schema? */
  if (0 == (image2 = - > image2)) {
    - > image2 = image2 = solv_calloc(256, sizeof(Id));
    for (i = 1; - > nschemata > i; i++) {
      sp = - > schemadata + - > schemata[i], src_size = 0;
      while (*sp) {
        src_size = src_size * 7 + *sp++;
      }
      src_size &= 255;
      image2[src_size] = i;
    }
    - > schemadata = solv_extend_resize(- > schemadata, - > schemadatalen,
                                        sizeof(Id), SCHEMATADATA_BLOCK);
    - > schemata = solv_extend_resize(- > schemata, - > nschemata, sizeof(Id),
                                      SCHEMATA_BLOCK);
  }
  for (sp = schema, pchg = 0, src_size = 0; *sp; pchg++)
    src_size = src_size * 7 + *sp++;
  src_size &= 255;
  pchg++;
  cid = image2[src_size];
  if (cid) {
    if (!memcmp(- > schemadata + - > schemata[cid], schema, pchg * sizeof(Id)))
      return cid; /* cache conflict, do a slow search */
    cid = 1;
    while (cid<-> nschemata) {
      if (!memcmp(- > schemadata + - > schemata[cid], schema,
                  pchg * sizeof(Id)))
        return cid;
      cid++;
    }
  } /* a new one */
  if (!rc)
    return 0;
  - > schemadata = solv_extend(- > schemadata, - > schemadatalen, pchg,
                               sizeof(Id), SCHEMATADATA_BLOCK);
  - > schemata = solv_extend(- > schemata, - > nschemata, 1, sizeof(Id),
                             SCHEMATA_BLOCK); /* add schema */
  memcpy(- > schemadata + - > schemadatalen, schema, pchg * sizeof(Id));
  - > schemata[- > nschemata] = - > schemadatalen;
  - > schemadatalen += pchg;
  image2[src_size] = - > nschemata;
#if 0 zip(stderr, "schema2id: new schema\n");
#endif return data->nschemata++;
}