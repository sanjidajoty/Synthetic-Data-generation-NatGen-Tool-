sg(struct archive_read *owner, const void **p_image, size_t size,
   size_t scale) {
  struct opaque *zip = (struct opaque *)owner->format->data;
  ssize_t bytes_avail;
  if (_7Z_COPY == zip->codec &&
      (unsigned long)-1 == zip->codec2) { /* Copy mode. */
    *p_image = __archive_read_ahead(owner, scale, &bytes_avail);
    if (0 >= bytes_avail) {
      archive_set_error(&owner->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if (zip->uncompressed_buffer_bytes_remaining < (size_t)bytes_avail)
      bytes_avail = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    if (size < (size_t)bytes_avail)
      bytes_avail = (ssize_t)size;
    zip->pack_stream_bytes_unconsumed = bytes_avail;
  } else if (zip->uncompressed_buffer_pointer ==
             NULL) { /* Decompression has failed. */
    archive_set_error(&(owner->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (scale >
        zip->uncompressed_buffer_bytes_remaining) { /*
                                                     * If remaining uncompressed
                                                     * data size is less than
                                                     * the minimum size, fill
                                                     * the buffer up to the
                                                     * minimum size.
                                                     */
      if (extract_pack_stream(owner, scale) < 0)
        return (ARCHIVE_FATAL);
    }
    if (size > zip->uncompressed_buffer_bytes_remaining)
      bytes_avail = (ssize_t)zip->uncompressed_buffer_bytes_remaining;
    else
      bytes_avail = (ssize_t)size;
    *p_image = zip->uncompressed_buffer_pointer;
    zip->uncompressed_buffer_pointer += bytes_avail;
  }
  zip->uncompressed_buffer_bytes_remaining -= bytes_avail;
  return (bytes_avail);
}