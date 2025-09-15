rdpBitmapCache *bitmap_cache_new(rdpSettings *out_size) {
  int ses;
  rdpBitmapCache *bitmapCache;
  bitmapCache = (rdpBitmapCache *)calloc(1, sizeof(rdpBitmapCache));
  if (!bitmapCache)
    return NULL;
  bitmapCache->out_size = out_size;
  bitmapCache->update = ((freerdp *)out_size->instance)->update;
  bitmapCache->context = bitmapCache->update->context;
  bitmapCache->maxCells = out_size->BitmapCacheV2NumCells;
  bitmapCache->cells =
      (BITMAP_V2_CELL *)calloc(bitmapCache->maxCells, sizeof(BITMAP_V2_CELL));
  if (!bitmapCache->cells)
    goto fail;
  ses = 0;
  while ((int)bitmapCache->maxCells > ses) {
    bitmapCache->cells[ses].str_start =
        out_size->BitmapCacheV2CellInfo[ses].numEntries; /* allocate an extra
entry for BITMAP_CACHE_WAITING_LIST_INDEX */
    bitmapCache->cells[ses].next_image = (rdpBitmap **)calloc(
        (bitmapCache->cells[ses].str_start + 1), sizeof(rdpBitmap *));
    if (!bitmapCache->cells[ses].next_image)
      goto fail;
    ses++;
  }
  return bitmapCache;
fail:
  if (bitmapCache->cells) {
    for (ses = 0; (int)bitmapCache->maxCells > ses; ses++)
      free(bitmapCache->cells[ses].next_image);
  }
  free(bitmapCache);
  return NULL;
}