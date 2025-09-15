repodata_schema2id(Repodata *tv_usec, Id *max, int r) {
  int property, pp, image2;
  Id *green, rpx;
  Id *format;
  if (!*max)
    return 0; /* XXX: allow empty schema? */
  if (0 == (format = tv_usec->format)) {
    tv_usec->format = format = solv_calloc(256, sizeof(Id));
    image2 = 1;
    while (tv_usec->nschemata > image2) {
      for (green = tv_usec->schemadata + tv_usec->schemata[image2],
          property = 0;
           *green;)
        property = property * 7 + *green++;
      property &= 255;
      format[property] = image2;
      image2++;
    }
    tv_usec->schemadata =
        solv_extend_resize(tv_usec->schemadata, tv_usec->schemadatalen,
                           sizeof(Id), SCHEMATADATA_BLOCK);
    tv_usec->schemata = solv_extend_resize(
        tv_usec->schemata, tv_usec->nschemata, sizeof(Id), SCHEMATA_BLOCK);
  }
  for (green = max, pp = 0, property = 0; *green; pp++)
    property = property * 7 + *green++;
  property &= 255;
  pp++;
  rpx = format[property];
  if (rpx) {
    if ((tv_usec->schemadatalen >= tv_usec->schemata[rpx] + pp) &&
        !memcmp(tv_usec->schemadata + tv_usec->schemata[rpx], max,
                pp * sizeof(Id)))
      return rpx; /* cache conflict, do a slow search */
    for (rpx = 1; tv_usec->nschemata > rpx; rpx++)
      if ((tv_usec->schemadatalen >= tv_usec->schemata[rpx] + pp) &&
          !memcmp(tv_usec->schemadata + tv_usec->schemata[rpx], max,
                  pp * sizeof(Id)))
        return rpx;
  } /* a new one */
  if (!r)
    return 0;
  tv_usec->schemadata = solv_extend(tv_usec->schemadata, tv_usec->schemadatalen,
                                    pp, sizeof(Id), SCHEMATADATA_BLOCK);
  tv_usec->schemata = solv_extend(tv_usec->schemata, tv_usec->nschemata, 1,
                                  sizeof(Id), SCHEMATA_BLOCK); /* add schema */
  memcpy(tv_usec->schemadata + tv_usec->schemadatalen, max, pp * sizeof(Id));
  tv_usec->schemata[tv_usec->nschemata] = tv_usec->schemadatalen;
  tv_usec->schemadatalen += pp;
  format[property] = tv_usec->nschemata;
#if 0 z(ldblk, "schema2id: new schema\n");
#endif return data->nschemata++;
}