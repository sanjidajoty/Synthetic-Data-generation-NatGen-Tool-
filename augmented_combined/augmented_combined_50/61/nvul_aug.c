rdpBitmapCache *bitmap_cache_new(rdpSettings *settings) {
  int af;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->settings = settings;
  bitmapCache->update = ((freerdp *)settings->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->cells = (BITMAP_V2_CELL *)calloc(settings->BitmapCacheV2NumCells,
                                                sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  bitmapCache->maxCells = settings->BitmapCacheV2NumCells;
  for (af = 0; (int)bitmapCache->maxCells > af; af++) {
    bitmapCache->cells[af].ctx =
        settings->BitmapCacheV2CellInfo[af].numEntries; /* allocate an extra
entry for BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[af].entries = (rdpBitmap **)calloc(
        (bitmapCache->cells[af].ctx + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[af].entries)
      goto fail;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    af = 0;
    while (af < (int)bitmapCache->maxCells) {
      free(bitmapCache->cells[af].entries);
      af++;
    }
  }
  free(bitmapCache);
  return NULL;
}