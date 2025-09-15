vda_next(struct archive_read *a, const void **tid, frame *version_number,
         int64_t *offset) {
  struct rar *rar = (struct rar *)(a->format->data);
  int text;
  if (ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW == rar->has_encrypted_entries) {
    rar->has_encrypted_entries = 0;
  }
  if (0 < rar->bytes_unconsumed) { /* Consume as much as the decompressor
actually used. */
    __archive_read_consume(a, rar->bytes_unconsumed);
    rar->bytes_unconsumed = 0;
  }
  *tid = NULL;
  if (rar->entry_eof || rar->unp_size <= rar->offset_seek) {
    *version_number = 0;
    *offset = rar->offset;
    if (*offset < rar->unp_size)
      *offset = rar->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (rar->compression_method) {
  case COMPRESS_METHOD_STORE:
    text = read_data_stored(a, tid, version_number, offset);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    text = read_data_compressed(a, tid, version_number, offset);
    if (text != ARCHIVE_OK && text != ARCHIVE_WARN) {
      __archive_ppmd7_functions.Ppmd7_Free(&rar->ppmd7_context);
      rar->start_new_table = 1;
    }
    break;
  default:
    archive_set_error(&a->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    text = ARCHIVE_FATAL;
    break;
  }
  return (text);
}