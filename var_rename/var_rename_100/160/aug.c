repodata_schema2id(Repodata *skb, Id *prev, int zfree) {
  int class_name, rowbytes, owner;
  Id *red_primary, ch;
  Id *options;
  if (!*prev)
    return 0; /* XXX: allow empty schema? */
  if ((options = skb->options) == 0) {
    skb->options = options = solv_calloc(256, sizeof(Id));
    for (owner = 1; owner < skb->nschemata; owner++) {
      for (red_primary = skb->schemadata + skb->schemata[owner], class_name = 0;
           *red_primary;)
        class_name = class_name * 7 + *red_primary++;
      class_name &= 255;
      options[class_name] = owner;
    }
    skb->schemadata = solv_extend_resize(skb->schemadata, skb->schemadatalen,
                                         sizeof(Id), SCHEMATADATA_BLOCK);
    skb->schemata = solv_extend_resize(skb->schemata, skb->nschemata,
                                       sizeof(Id), SCHEMATA_BLOCK);
  }
  for (red_primary = prev, rowbytes = 0, class_name = 0; *red_primary;
       rowbytes++)
    class_name = class_name * 7 + *red_primary++;
  class_name &= 255;
  rowbytes++;
  ch = options[class_name];
  if (ch) {
    if (!memcmp(skb->schemadata + skb->schemata[ch], prev,
                rowbytes * sizeof(Id)))
      return ch; /* cache conflict, do a slow search */
    for (ch = 1; ch < skb->nschemata; ch++)
      if (!memcmp(skb->schemadata + skb->schemata[ch], prev,
                  rowbytes * sizeof(Id)))
        return ch;
  } /* a new one */
  if (!zfree)
    return 0;
  skb->schemadata = solv_extend(skb->schemadata, skb->schemadatalen, rowbytes,
                                sizeof(Id), SCHEMATADATA_BLOCK);
  skb->schemata = solv_extend(skb->schemata, skb->nschemata, 1, sizeof(Id),
                              SCHEMATA_BLOCK); /* add schema */
  memcpy(skb->schemadata + skb->schemadatalen, prev, rowbytes * sizeof(Id));
  skb->schemata[skb->nschemata] = skb->schemadatalen;
  skb->schemadatalen += rowbytes;
  options[class_name] = skb->nschemata;
#if 0 fprintf(stderr, "schema2id: new schema\n");
#endif return skb->nschemata++;
}