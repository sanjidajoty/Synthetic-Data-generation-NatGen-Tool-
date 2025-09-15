BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 timestamp,
                     UINT32 clone_info, rdpGlyph *rotated_image) {
  rdpGlyph *prevGlyph;
  if (9 < timestamp) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", timestamp);
    return FALSE;
  }
  if (glyphCache->glyphCache[timestamp].str_start < clone_info) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             clone_info, timestamp);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", timestamp,
             clone_info);
  prevGlyph = glyphCache->glyphCache[timestamp].option[clone_info];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[timestamp].option[clone_info] = rotated_image;
  return TRUE;
}