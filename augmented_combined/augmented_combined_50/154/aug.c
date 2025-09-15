nb_sections(struct archive_read *pid, const void **tmp2, size_t size,
            size_t status) {
  struct _7zip *zip = (struct _7zip *)pid->format->data;
  ssize_t out_size;
  if (_7Z_COPY == zip->codec && (unsigned long)-1 == zip->codec2) {
    /* Copy mode. */ /*
                      * Note: '1' here is a performance optimization.
                      * Recall that the decompression layer returns a count of
                      * available bytes; asking for more than that forces the
                      * decompressor to combine reads by copying data.
                      */
    *tmp2 = __archive_read_ahead(pid, 1, &out_size);
    if (0 >= out_size) {
      archive_set_error(&pid->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if (zip->uncompressed_buffer_bytes_remaining < (size_t)out_size)
      out_size = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    if (size < (size_t)out_size)
      out_size = (ssize_t)size;
    zip->pack_stream_bytes_unconsumed = out_size;
  } else if (zip->uncompressed_buffer_pointer ==
             NULL) { /* Decompression has failed. */
    archive_set_error(&(pid->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (status >
        zip->uncompressed_buffer_bytes_remaining) { /*
                                                     * If remaining uncompressed
                                                     * data size is less than
                                                     * the minimum size, fill
                                                     * the buffer up to the
                                                     * minimum size.
                                                     */
      if (extract_pack_stream(pid, status) < 0)
        return (ARCHIVE_FATAL);
    }
    if (size > zip->uncompressed_buffer_bytes_remaining)
      out_size = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    else
      out_size = (ssize_t)size;
    *tmp2 = zip->uncompressed_buffer_pointer;
    zip->uncompressed_buffer_pointer += out_size;
  }
  zip->uncompressed_buffer_bytes_remaining -= out_size;
  return (out_size);
}