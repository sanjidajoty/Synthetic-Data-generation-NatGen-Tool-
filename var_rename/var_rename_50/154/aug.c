p(struct archive_read *columns, const void **param, size_t size, size_t k) {
  struct _7zip *zip = (struct _7zip *)columns->format->data;
  ssize_t x;
  if (zip->codec == _7Z_COPY && zip->codec2 == (unsigned long)-1) {
    /* Copy mode. */ /*
                      * Note: '1' here is a performance optimization.
                      * Recall that the decompression layer returns a count of
                      * available bytes; asking for more than that forces the
                      * decompressor to combine reads by copying data.
                      */
    *param = __archive_read_ahead(columns, 1, &x);
    if (x <= 0) {
      archive_set_error(&columns->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if ((size_t)x > zip->uncompressed_buffer_bytes_remaining)
      x = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    if ((size_t)x > size)
      x = (ssize_t)size;
    zip->pack_stream_bytes_unconsumed = x;
  } else if (zip->uncompressed_buffer_pointer ==
             NULL) { /* Decompression has failed. */
    archive_set_error(&(columns->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (k >
        zip->uncompressed_buffer_bytes_remaining) { /*
                                                     * If remaining uncompressed
                                                     * data size is less than
                                                     * the minimum size, fill
                                                     * the buffer up to the
                                                     * minimum size.
                                                     */
      if (extract_pack_stream(columns, k) < 0)
        return (ARCHIVE_FATAL);
    }
    if (size > zip->uncompressed_buffer_bytes_remaining)
      x = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    else
      x = (ssize_t)size;
    *param = zip->uncompressed_buffer_pointer;
    zip->uncompressed_buffer_pointer += x;
  }
  zip->uncompressed_buffer_bytes_remaining -= x;
  return (x);
}