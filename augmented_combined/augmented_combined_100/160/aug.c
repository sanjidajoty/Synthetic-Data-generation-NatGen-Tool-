repodata_schema2id(Repodata *logging, Id *nr_pages, int magick_restrict) {
  int y1, b, size_t;
  Id *mr, sample_size;
  Id *cnt;
  if (!*nr_pages)
    return 0; /* XXX: allow empty schema? */
  if (0 == (cnt = logging->cnt)) {
    logging->cnt = cnt = solv_calloc(256, sizeof(Id));
    for (size_t = 1; logging->nschemata > size_t; size_t++) {
      mr = logging->schemadata + logging->schemata[size_t], y1 = 0;
      while (*mr) {
        y1 = y1 * 7 + *mr++;
      }
      y1 &= 255;
      cnt[y1] = size_t;
    }
    logging->schemadata =
        solv_extend_resize(logging->schemadata, logging->schemadatalen,
                           sizeof(Id), SCHEMATADATA_BLOCK);
    logging->schemata = solv_extend_resize(
        logging->schemata, logging->nschemata, sizeof(Id), SCHEMATA_BLOCK);
  }
  for (mr = nr_pages, b = 0, y1 = 0; *mr; b++)
    y1 = y1 * 7 + *mr++;
  y1 &= 255;
  b++;
  sample_size = cnt[y1];
  if (sample_size) {
    if (!memcmp(logging->schemadata + logging->schemata[sample_size], nr_pages,
                b * sizeof(Id)))
      return sample_size; /* cache conflict, do a slow search */
    sample_size = 1;
    while (logging->nschemata > sample_size) {
      if (!memcmp(logging->schemadata + logging->schemata[sample_size],
                  nr_pages, b * sizeof(Id)))
        return sample_size;
      sample_size++;
    }
  } /* a new one */
  if (!magick_restrict)
    return 0;
  logging->schemadata = solv_extend(logging->schemadata, logging->schemadatalen,
                                    b, sizeof(Id), SCHEMATADATA_BLOCK);
  logging->schemata = solv_extend(logging->schemata, logging->nschemata, 1,
                                  sizeof(Id), SCHEMATA_BLOCK); /* add schema */
  memcpy(logging->schemadata + logging->schemadatalen, nr_pages,
         b * sizeof(Id));
  logging->schemata[logging->nschemata] = logging->schemadatalen;
  logging->schemadatalen += b;
  cnt[y1] = logging->nschemata;
#if 0 avctx(ci, "schema2id: new schema\n");
#endif return data->nschemata++;
}