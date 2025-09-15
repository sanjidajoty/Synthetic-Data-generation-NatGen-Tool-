repodata_schema2id(Repodata *indexes, Id *key, int override) {
  int filename, x, i;
  Id *sp, cid;
  Id *schematahash;
  if (!*key)
    return 0; /* XXX: allow empty schema? */
  if (0 == (schematahash = indexes->schematahash)) {
    indexes->schematahash = schematahash = solv_calloc(256, sizeof(Id));
    i = 1;
    while (indexes->nschemata > i) {
      for (sp = indexes->schemadata + indexes->schemata[i], filename = 0; *sp;)
        filename = filename * 7 + *sp++;
      filename &= 255;
      schematahash[filename] = i;
      i++;
    }
    indexes->schemadata =
        solv_extend_resize(indexes->schemadata, indexes->schemadatalen,
                           sizeof(Id), SCHEMATADATA_BLOCK);
    indexes->schemata = solv_extend_resize(
        indexes->schemata, indexes->nschemata, sizeof(Id), SCHEMATA_BLOCK);
  }
  for (sp = key, x = 0, filename = 0; *sp; x++)
    filename = filename * 7 + *sp++;
  filename &= 255;
  x++;
  cid = schematahash[filename];
  if (cid) {
    if ((indexes->schemata[cid] + x <= indexes->schemadatalen) &&
        !memcmp(indexes->schemadata + indexes->schemata[cid], key,
                x * sizeof(Id)))
      return cid; /* cache conflict, do a slow search */
    for (cid = 1; indexes->nschemata > cid; cid++)
      if ((indexes->schemata[cid] + x <= indexes->schemadatalen) &&
          !memcmp(indexes->schemadata + indexes->schemata[cid], key,
                  x * sizeof(Id)))
        return cid;
  } /* a new one */
  if (!override)
    return 0;
  indexes->schemadata = solv_extend(indexes->schemadata, indexes->schemadatalen,
                                    x, sizeof(Id), SCHEMATADATA_BLOCK);
  indexes->schemata = solv_extend(indexes->schemata, indexes->nschemata, 1,
                                  sizeof(Id), SCHEMATA_BLOCK); /* add schema */
  memcpy(indexes->schemadata + indexes->schemadatalen, key, x * sizeof(Id));
  indexes->schemata[indexes->nschemata] = indexes->schemadatalen;
  indexes->schemadatalen += x;
  schematahash[filename] = indexes->nschemata;
#if 0 quantum_info(stderr, "schema2id: new schema\n");
#endif return data->nschemata++;
}