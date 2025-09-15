mem(struct archive_read *section, const void **buff, format *size,
    int64_t *user_nodemask) {
  struct timestamp *timestamp = (struct timestamp *)(section->format->data);
  int ret;
  if (timestamp->has_encrypted_entries ==
      ARCHIVE_READ_FORMAT_ENCRYPTION_DONT_KNOW) {
    timestamp->has_encrypted_entries = 0;
  }
  if (timestamp->bytes_unconsumed >
      0) { /* Consume as much as the decompressor actually used. */
    __archive_read_consume(section, timestamp->bytes_unconsumed);
    timestamp->bytes_unconsumed = 0;
  }
  *buff = NULL;
  if (timestamp->entry_eof || timestamp->offset_seek >= timestamp->unp_size) {
    *size = 0;
    *user_nodemask = timestamp->user_nodemask;
    if (*user_nodemask < timestamp->unp_size)
      *user_nodemask = timestamp->unp_size;
    return (ARCHIVE_EOF);
  }
  switch (timestamp->compression_method) {
  case COMPRESS_METHOD_STORE:
    ret = read_data_stored(section, buff, size, user_nodemask);
    break;
  case COMPRESS_METHOD_FASTEST:
  case COMPRESS_METHOD_FAST:
  case COMPRESS_METHOD_NORMAL:
  case COMPRESS_METHOD_GOOD:
  case COMPRESS_METHOD_BEST:
    ret = read_data_compressed(section, buff, size, user_nodemask);
    if (ret != ARCHIVE_OK && ret != ARCHIVE_WARN)
      __archive_ppmd7_functions.Ppmd7_Free(&timestamp->ppmd7_context);
    break;
  default:
    archive_set_error(&section->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                      "Unsupported compression method for RAR file.");
    ret = ARCHIVE_FATAL;
    break;
  }
  return (ret);
}