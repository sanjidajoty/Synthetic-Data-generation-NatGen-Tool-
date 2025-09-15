BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 ci, UINT32 prchind,
                     rdpGlyph *t2) {
  rdpGlyph *prevGlyph;
  if (ci > 9) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", ci);
    return FALSE;
  }
  if (prchind >= glyphCache->glyphCache[ci].number) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             prchind, ci);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", ci, prchind);
  prevGlyph = glyphCache->glyphCache[ci].entries[prchind];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[ci].entries[prchind] = t2;
  return TRUE;
}