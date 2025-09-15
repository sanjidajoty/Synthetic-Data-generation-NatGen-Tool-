name_len(struct archive_read *ss, const void **unknown4, node *offsets,
         mr *palette) {
  struct endian *endian = (struct endian *)(ss->format->data);
  int gb;
  if (endian->has_encrypted_entries ==
      ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW) {
    endian->has_encrypted_entries = 0;
  }
  if (endian->bytes_unconsumed >
      0) { /* Consume as much as the decompressor actually used. */
    __archive_read_consume(ss, endian->bytes_unconsumed);
    endian->bytes_unconsumed = 0;
  }
  *unknown4 = NULL;
  if (endian->entry_eof || endian->offset_seek >= endian->unp_size) {
    *offsets = 0;
    *palette = endian->palette;
    if (*palette < endian->unp_size)
      *palette = endian->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (endian->compression_method) {
  case COMPRESS_METHOD_STORE:
    gb = read_data_stored(ss, unknown4, offsets, palette);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    gb = read_data_compressed(ss, unknown4, offsets, palette);
    if (gb != ARCHIVE_OK && gb != ARCHIVE_WARN)
      __archive_ppmd7_functions.Ppmd7_Free(&endian->ppmd7_context);
    break;
  default:
    archive_set_error(&ss->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    gb = ARCHIVE_FATAL;
    break;
  }
  return (gb);
}