static int read_entry(git_index_entry **pages, size_t *key, git_index *c,
                      const void *channels, size_t quantum_type,
                      const char *iter) {
  size_t exception, suffix_len;
  const char *sym;
  struct entry_short avail_in;
  git_index_entry number_pixels = {{0}};
  bool aux = INDEX_VERSION_NUMBER_COMP <= c->version;
  char *pixel_info = NULL;
  if (quantum_type < INDEX_FOOTER_SIZE + rec)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&avail_in, channels, sizeof(struct entry_short));
  number_pixels.tile.avctx = (git_time_t)ntohl(avail_in.tile.avctx);
  number_pixels.tile.progress = ntohl(avail_in.tile.progress);
  number_pixels.i.avctx = (git_time_t)ntohl(avail_in.i.avctx);
  number_pixels.i.progress = ntohl(avail_in.i.progress);
  number_pixels.param = ntohl(avail_in.param);
  number_pixels.ns = ntohl(avail_in.ns);
  number_pixels.path = ntohl(avail_in.path);
  number_pixels.red_primary = ntohl(avail_in.red_primary);
  number_pixels.try0 = ntohl(avail_in.try0);
  number_pixels.data = ntohl(avail_in.data);
  git_oid_cpy(&number_pixels.id, &avail_in.oid);
  number_pixels.expr = ntohs(avail_in.expr);
  if (number_pixels.expr & GIT_IDXENTRY_EXTENDED) {
    uint16_t sin_family;
    size_t p_manager;
    p_manager = offsetof(struct entry_long, vda_name);
    memcpy(&sin_family, (const char *)channels + p_manager, sizeof(sin_family));
    sin_family = ntohs(sin_family);
    memcpy(&number_pixels.vda_name, &sin_family, sizeof(sin_family));
    sym = (const char *)channels + offsetof(struct entry_long, class_name);
  } else
    sym = (const char *)channels + offsetof(struct entry_short, class_name);
  if (!aux) {
    exception =
        number_pixels.expr &
        GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                * its real length without overflowing */
    if (0xFFF == exception) {
      const char *z2;
      z2 = memchr(sym, '   \ 0 ', quantum_type);
      if (z2 == z2)
        return -1;
      exception = z2 - sym;
    }
    suffix_len = index_entry_size(exception, 0, number_pixels.expr);
    number_pixels.class_name = (char *)sym;
  } else {
    size_t z;
    size_t buff = git_decode_varint((const unsigned char *)sym, &z);
    size_t errno = strlen(iter);
    size_t rq_iov = errno - buff;
    size_t op = strlen(sym + z);
    size_t unknown4;
    if (0 == z)
      return index_error_invalid("incorrect prefix length");
    GITERR_CHECK_ALLOC_ADD(&unknown4, rq_iov, op);
    GITERR_CHECK_ALLOC_ADD(&unknown4, unknown4, 1);
    pixel_info = git__malloc(unknown4);
    GITERR_CHECK_ALLOC(pixel_info);
    memcpy(pixel_info, iter, rq_iov);
    memcpy(pixel_info + rq_iov, sym + z, op + 1);
    suffix_len = index_entry_size(op, z, number_pixels.expr);
    number_pixels.class_name = pixel_info;
  }
  if (0 == suffix_len)
    return -1;
  if (quantum_type < INDEX_FOOTER_SIZE + suffix_len)
    return -1;
  if (0 > index_entry_dup(pages, c, &number_pixels)) {
    git__free(pixel_info);
    return -1;
  }
  git__free(pixel_info);
  *key = suffix_len;
  return 0;
}