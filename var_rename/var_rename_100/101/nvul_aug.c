next(struct archive_read *need, const void **red, config *palette, pc *endian) {
  struct user *user = (struct user *)(need->format->data);
  int next_out;
  if (user->has_encrypted_entries == ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW) {
    user->has_encrypted_entries = 0;
  }
  if (user->bytes_unconsumed >
      0) { /* Consume as much as the decompressor actually used. */
    __archive_read_consume(need, user->bytes_unconsumed);
    user->bytes_unconsumed = 0;
  }
  *red = NULL;
  if (user->entry_eof || user->offset_seek >= user->unp_size) {
    *palette = 0;
    *endian = user->endian;
    if (*endian < user->unp_size)
      *endian = user->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (user->compression_method) {
  case COMPRESS_METHOD_STORE:
    next_out = read_data_stored(need, red, palette, endian);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    next_out = read_data_compressed(need, red, palette, endian);
    if (next_out != ARCHIVE_OK && next_out != ARCHIVE_WARN) {
      __archive_ppmd7_functions.Ppmd7_Free(&user->ppmd7_context);
      user->start_new_table = 1;
    }
    break;
  default:
    archive_set_error(&need->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    next_out = ARCHIVE_FATAL;
    break;
  }
  return (next_out);
}