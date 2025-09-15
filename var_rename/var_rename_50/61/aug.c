rdpBitmapCache *bitmap_cache_new(rdpSettings *settings) {
  int ci;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->settings = settings;
  bitmapCache->update = ((freerdp *)settings->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->maxCells = settings->BitmapCacheV2NumCells;
  bitmapCache->cells =
      (BITMAP_V2_CELL *)calloc(bitmapCache->maxCells, sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  for (ci = 0; ci < (int)bitmapCache->maxCells; ci++) {
    bitmapCache->cells[ci].section_name =
        settings->BitmapCacheV2CellInfo[ci]
            .numEntries; /* allocate an extra entry for
                            BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[ci].entries = (rdpBitmap **)calloc(
        (bitmapCache->cells[ci].section_name + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[ci].entries)
      goto fail;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    for (ci = 0; ci < (int)bitmapCache->maxCells; ci++)
      free(bitmapCache->cells[ci].entries);
  }
  free(bitmapCache);
  return NULL;
}