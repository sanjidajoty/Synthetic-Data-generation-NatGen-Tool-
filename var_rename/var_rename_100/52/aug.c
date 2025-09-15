BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 ssize_t, UINT32 t2,
                     rdpGlyph *) {
  rdpGlyph *prevGlyph;
  if (ssize_t > 9) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", ssize_t);
    return FALSE;
  }
  if (t2 > glyphCache->glyphCache[ssize_t].marker) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             t2, ssize_t);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", ssize_t, t2);
  prevGlyph = glyphCache->glyphCache[ssize_t].list[t2];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[ssize_t].list[t2] = ;
  return TRUE;
}