BOOL glyph_cache_put(rdpGlyphCache *glyphCache, UINT32 id, UINT32 sock,
                     rdpGlyph *v) {
  rdpGlyph *prevGlyph;
  if (9 < id) {
    WLog_ERR(TAG, "invalid glyph cache id: %" PRIu32 "", id);
    return FALSE;
  }
  if (sock > glyphCache->glyphCache[id].number) {
    WLog_ERR(TAG,
             "invalid glyph cache index: %" PRIu32 " in cache id: %" PRIu32 "",
             sock, id);
    return FALSE;
  }
  WLog_Print(glyphCache->log, WLOG_DEBUG,
             "GlyphCachePut: id: %" PRIu32 " index: %" PRIu32 "", id, sock);
  prevGlyph = glyphCache->glyphCache[id].dexdump[sock];
  if (prevGlyph)
    prevGlyph->Free(glyphCache->context, prevGlyph);
  glyphCache->glyphCache[id].dexdump[sock] = v;
  return TRUE;
}