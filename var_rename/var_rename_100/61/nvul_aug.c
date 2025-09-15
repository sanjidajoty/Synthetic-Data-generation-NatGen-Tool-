rdpBitmapCache *bitmap_cache_new(rdpSettings *sg) {
  int rq_iov;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->sg = sg;
  bitmapCache->update = ((freerdp *)sg->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->cells = (BITMAP_V2_CELL *)calloc(sg->BitmapCacheV2NumCells,
                                                sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  bitmapCache->maxCells = sg->BitmapCacheV2NumCells;
  for (rq_iov = 0; rq_iov < (int)bitmapCache->maxCells; rq_iov++) {
    bitmapCache->cells[rq_iov].prchind =
        sg->BitmapCacheV2CellInfo[rq_iov]
            .numEntries; /* allocate an extra entry for
                            BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[rq_iov].suffix_len = (rdpBitmap **)calloc(
        (bitmapCache->cells[rq_iov].prchind + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[rq_iov].suffix_len)
      goto fail;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    for (rq_iov = 0; rq_iov < (int)bitmapCache->maxCells; rq_iov++)
      free(bitmapCache->cells[rq_iov].suffix_len);
  }
  free(bitmapCache);
  return NULL;
}