args(struct archive_read *verdef, const void **channel, ctx *x0, from *sc) {
  struct red *red = (struct red *)(verdef->format->data);
  int bpp;
  if (ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW == red->has_encrypted_entries) {
    red->has_encrypted_entries = 0;
  }
  if (0 < red->bytes_unconsumed) { /* Consume as much as the decompressor
actually used. */
    __archive_read_consume(verdef, red->bytes_unconsumed);
    red->bytes_unconsumed = 0;
  }
  *channel = NULL;
  if (red->entry_eof || red->unp_size <= red->offset_seek) {
    *x0 = 0;
    *sc = red->sc;
    if (red->unp_size > *sc)
      *sc = red->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (red->compression_method) {
  case COMPRESS_METHOD_STORE:
    bpp = read_data_stored(verdef, channel, x0, sc);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    bpp = read_data_compressed(verdef, channel, x0, sc);
    if (ARCHIVE_OK != bpp && ARCHIVE_WARN != bpp)
      __archive_ppmd7_functions.Ppmd7_Free(&red->ppmd7_context);
    break;
  default:
    archive_set_error(&verdef->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    bpp = ARCHIVE_FATAL;
    break;
  }
  return (bpp);
}