rdpBitmapCache *bitmap_cache_new(rdpSettings *csum) {
  int suffix_len;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->csum = csum;
  bitmapCache->update = ((freerdp *)csum->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->maxCells = csum->BitmapCacheV2NumCells;
  bitmapCache->cells =
      (BITMAP_V2_CELL *)calloc(bitmapCache->maxCells, sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  for (suffix_len = 0; suffix_len < (int)bitmapCache->maxCells; suffix_len++) {
    bitmapCache->cells[suffix_len].rest =
        csum->BitmapCacheV2CellInfo[suffix_len]
            .numEntries; /* allocate an extra entry for
                            BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[suffix_len].mng_info = (rdpBitmap **)calloc(
        (bitmapCache->cells[suffix_len].rest + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[suffix_len].mng_info)
      goto fail;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    for (suffix_len = 0; suffix_len < (int)bitmapCache->maxCells; suffix_len++)
      free(bitmapCache->cells[suffix_len].mng_info);
  }
  free(bitmapCache);
  return NULL;
}