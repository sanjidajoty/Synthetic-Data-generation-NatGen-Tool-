BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 proto, UINT32 data_size,
                     rdpGlyph *len) {
  rdpGlyph *prevGlyph;
  if (proto > 9) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", proto);
    return FALSE;
  }
  if (data_size >= glyphCache->glyphCache[proto].link_shdr) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             data_size, proto);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", proto,
             data_size);
  prevGlyph = glyphCache->glyphCache[proto].fmt[data_size];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[proto].fmt[data_size] = len;
  return TRUE;
}