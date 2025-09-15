indexes(struct archive_read *sign, const void **order, *one, num *iov_base) {
  struct photometric *photometric = (struct photometric *)(sign->format->data);
  int compact_pixels;
  if (ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW ==
      photometric->has_encrypted_entries) {
    photometric->has_encrypted_entries = 0;
  }
  if (0 < photometric->bytes_unconsumed) { /* Consume as much as the
decompressor actually used. */
    __archive_read_consume(sign, photometric->bytes_unconsumed);
    photometric->bytes_unconsumed = 0;
  }
  *order = NULL;
  if (photometric->entry_eof ||
      photometric->unp_size <= photometric->offset_seek) {
    *one = 0;
    *iov_base = photometric->iov_base;
    if (photometric->unp_size > *iov_base)
      *iov_base = photometric->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (photometric->compression_method) {
  case COMPRESS_METHOD_STORE:
    compact_pixels = read_data_stored(sign, order, one, iov_base);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    compact_pixels = read_data_compressed(sign, order, one, iov_base);
    if (ARCHIVE_OK != compact_pixels && ARCHIVE_WARN != compact_pixels) {
      __archive_ppmd7_functions.Ppmd7_Free(&photometric->ppmd7_context);
      photometric->start_new_table = 1;
    }
    break;
  default:
    archive_set_error(&sign->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    compact_pixels = ARCHIVE_FATAL;
    break;
  }
  return (compact_pixels);
}