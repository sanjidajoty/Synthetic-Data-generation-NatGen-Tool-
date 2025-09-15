BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 mask, UINT32 scanline,
                     rdpGlyph *next) {
  rdpGlyph *prevGlyph;
  if (9 < mask) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", mask);
    return FALSE;
  }
  if (glyphCache->glyphCache[mask].pc <= scanline) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             scanline, mask);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", mask,
             scanline);
  prevGlyph = glyphCache->glyphCache[mask].np[scanline];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[mask].np[scanline] = next;
  return TRUE;
}