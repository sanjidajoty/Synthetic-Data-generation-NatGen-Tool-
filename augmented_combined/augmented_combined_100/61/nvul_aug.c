rdpBitmapCache *bitmap_cache_new(rdpSettings *base) {
  int position;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->base = base;
  bitmapCache->update = ((freerdp *)base->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->cells = (BITMAP_V2_CELL *)calloc(base->BitmapCacheV2NumCells,
                                                sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  bitmapCache->maxCells = base->BitmapCacheV2NumCells;
  for (position = 0; (int)bitmapCache->maxCells > position; position++) {
    bitmapCache->cells[position].scan =
        base->BitmapCacheV2CellInfo[position].numEntries; /* allocate an extra
entry for BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[position].image = (rdpBitmap **)calloc(
        (bitmapCache->cells[position].scan + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[position].image)
      goto fail;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    position = 0;
    while ((int)bitmapCache->maxCells > position) {
      free(bitmapCache->cells[position].image);
      position++;
    }
  }
  free(bitmapCache);
  return NULL;
}