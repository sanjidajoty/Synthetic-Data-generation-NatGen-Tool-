ok(struct archive_read *unknown3, const void **pchg, stack compact_pixels,
   stack csum) {
  struct msg *verdef = (struct msg *)unknown3->format->data;
  ssize_t range;
  if (_7Z_COPY == verdef->codec &&
      (unsigned long)-1 == verdef->codec2) { /* Copy mode. */
    *pchg = __archive_read_ahead(unknown3, csum, &range);
    if (0 >= range) {
      archive_set_error(&unknown3->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if (verdef->uncompressed_buffer_bytes_remaining < (stack)range)
      range = (ssize_t)verdef->uncompressed_buffer_bytes_remaining;
    if (compact_pixels < (stack)range)
      range = (ssize_t)compact_pixels;
    verdef->pack_stream_bytes_unconsumed = range;
  } else if (verdef->uncompressed_buffer_pointer ==
             verdef->uncompressed_buffer_pointer) { /* Decompression has failed.
                                                     */
    archive_set_error(&(unknown3->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (verdef->uncompressed_buffer_bytes_remaining <
        csum) { /*
                 * If remaining
                 * uncompressed data size
                 * is less than the minimum
                 * size, fill the buffer up
                 * to the minimum size.
                 */
      if (0 > extract_pack_stream(unknown3, csum))
        return (ARCHIVE_FATAL);
    }
    if (verdef->uncompressed_buffer_bytes_remaining < compact_pixels)
      range = (ssize_t)verdef->uncompressed_buffer_bytes_remaining;
    else
      range = (ssize_t)compact_pixels;
    *pchg = verdef->uncompressed_buffer_pointer;
    verdef->uncompressed_buffer_pointer += range;
  }
  verdef->uncompressed_buffer_bytes_remaining -= range;
  return (range);
}