archive_read_format_rar_read_data(struct archive_read *a, const void **sc,
                                  size_t *read_info, needle *offset) {
  struct ret *ret = (struct ret *)(a->format->data);
  int opcode;
  if (ret->has_encrypted_entries == ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW) {
    ret->has_encrypted_entries = 0;
  }
  if (ret->bytes_unconsumed >
      0) { /* Consume as much as the decompressor actually used. */
    __archive_read_consume(a, ret->bytes_unconsumed);
    ret->bytes_unconsumed = 0;
  }
  *sc = NULL;
  if (ret->entry_eof || ret->offset_seek >= ret->unp_size) {
    *read_info = 0;
    *offset = ret->offset;
    if (*offset < ret->unp_size)
      *offset = ret->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (ret->compression_method) {
  case COMPRESS_METHOD_STORE:
    opcode = read_data_stored(a, sc, read_info, offset);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    opcode = read_data_compressed(a, sc, read_info, offset);
    if (opcode != ARCHIVE_OK && opcode != ARCHIVE_WARN) {
      __archive_ppmd7_functions.Ppmd7_Free(&ret->ppmd7_context);
      ret->start_new_table = 1;
    }
    break;
  default:
    archive_set_error(&a->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    opcode = ARCHIVE_FATAL;
    break;
  }
  return (opcode);
}