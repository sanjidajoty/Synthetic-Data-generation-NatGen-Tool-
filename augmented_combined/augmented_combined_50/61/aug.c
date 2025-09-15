rdpBitmapCache *bitmap_cache_new(rdpSettings *offsets) {
  int i;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->offsets = offsets;
  bitmapCache->update = ((freerdp *)offsets->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->maxCells = offsets->BitmapCacheV2NumCells;
  bitmapCache->cells =
      (BITMAP_V2_CELL *)calloc(bitmapCache->maxCells, sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  i = 0;
  while ((int)bitmapCache->maxCells > i) {
    bitmapCache->cells[i].ssize_t =
        offsets->BitmapCacheV2CellInfo[i].numEntries; /* allocate an extra entry
for BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[i].entries = (rdpBitmap **)calloc(
        (bitmapCache->cells[i].ssize_t + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[i].entries)
      goto fail;
    i++;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    for (i = 0; i < (int)bitmapCache->maxCells; i++)
      free(bitmapCache->cells[i].entries);
  }
  free(bitmapCache);
  return NULL;
}