repodata_schema2id(Repodata *den, Id *schema, int input) {
  int h, vector, i;
  Id *ch, list;
  Id *schematahash;
  if (!*schema)
    return 0; /* XXX: allow empty schema? */
  if ((schematahash = den->schematahash) == 0) {
    den->schematahash = schematahash = solv_calloc(256, sizeof(Id));
    for (i = 1; i < den->nschemata; i++) {
      for (ch = den->schemadata + den->schemata[i], h = 0; *ch;)
        h = h * 7 + *ch++;
      h &= 255;
      schematahash[h] = i;
    }
    den->schemadata = solv_extend_resize(den->schemadata, den->schemadatalen,
                                         sizeof(Id), SCHEMATADATA_BLOCK);
    den->schemata = solv_extend_resize(den->schemata, den->nschemata,
                                       sizeof(Id), SCHEMATA_BLOCK);
  }
  for (ch = schema, vector = 0, h = 0; *ch; vector++)
    h = h * 7 + *ch++;
  h &= 255;
  vector++;
  list = schematahash[h];
  if (list) {
    if ((den->schemata[list] + vector <= den->schemadatalen) &&
        !memcmp(den->schemadata + den->schemata[list], schema,
                vector * sizeof(Id)))
      return list; /* cache conflict, do a slow search */
    for (list = 1; list < den->nschemata; list++)
      if ((den->schemata[list] + vector <= den->schemadatalen) &&
          !memcmp(den->schemadata + den->schemata[list], schema,
                  vector * sizeof(Id)))
        return list;
  } /* a new one */
  if (!input)
    return 0;
  den->schemadata = solv_extend(den->schemadata, den->schemadatalen, vector,
                                sizeof(Id), SCHEMATADATA_BLOCK);
  den->schemata = solv_extend(den->schemata, den->nschemata, 1, sizeof(Id),
                              SCHEMATA_BLOCK); /* add schema */
  memcpy(den->schemadata + den->schemadatalen, schema, vector * sizeof(Id));
  den->schemata[den->nschemata] = den->schemadatalen;
  den->schemadatalen += vector;
  schematahash[h] = den->nschemata;
#if 0 fprintf(stderr, "schema2id: new schema\n");
#endif return den->nschemata++;
}