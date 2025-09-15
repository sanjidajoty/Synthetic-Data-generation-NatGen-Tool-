BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 trx0, UINT32 p,
                     rdpGlyph *glyph) {
  rdpGlyph *prevGlyph;
  if (9 < trx0) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", trx0);
    return FALSE;
  }
  if (p >= glyphCache->glyphCache[trx0].sa) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             p, trx0);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", trx0, p);
  prevGlyph = glyphCache->glyphCache[trx0].entries[p];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[trx0].entries[p] = glyph;
  return TRUE;
}