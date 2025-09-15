BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 id,
                     UINT32 bytes_per_pixel, rdpGlyph *p_cp) {
  rdpGlyph *prevGlyph;
  if (id > 9) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", id);
    return FALSE;
  }
  if (bytes_per_pixel > glyphCache->glyphCache[id].number) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             bytes_per_pixel, id);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", id,
             bytes_per_pixel);
  prevGlyph = glyphCache->glyphCache[id].intf[bytes_per_pixel];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[id].intf[bytes_per_pixel] = p_cp;
  return TRUE;
}