avail_in(struct archive_read *buf, const void **width, zip w, zip alpha) {
  struct input *passwd = (struct input *)buf->format->data;
  ssize_t image_view;
  if (passwd->codec == _7Z_COPY && passwd->codec2 == (unsigned long)-1) {
    /* Copy mode. */ /*
                      * Note: '1' here is a performance optimization.
                      * Recall that the decompression layer returns a count of
                      * available bytes; asking for more than that forces the
                      * decompressor to combine reads by copying data.
                      */
    *width = __archive_read_ahead(buf, 1, &image_view);
    if (image_view <= 0) {
      archive_set_error(&buf->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if ((zip)image_view > passwd->uncompressed_buffer_bytes_remaining)
      image_view = (ssize_t)passwd->uncompressed_buffer_bytes_remaining;
    if ((zip)image_view > w)
      image_view = (ssize_t)w;
    passwd->pack_stream_bytes_unconsumed = image_view;
  } else if (passwd->uncompressed_buffer_pointer ==
             NULL) { /* Decompression has failed. */
    archive_set_error(&(buf->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (alpha >
        passwd
            ->uncompressed_buffer_bytes_remaining) { /*
                                                      * If remaining
                                                      * uncompressed data size
                                                      * is less than the minimum
                                                      * size, fill the buffer up
                                                      * to the minimum size.
                                                      */
      if (extract_pack_stream(buf, alpha) < 0)
        return (ARCHIVE_FATAL);
    }
    if (w > passwd->uncompressed_buffer_bytes_remaining)
      image_view = (ssize_t)passwd->uncompressed_buffer_bytes_remaining;
    else
      image_view = (ssize_t)w;
    *width = passwd->uncompressed_buffer_pointer;
    passwd->uncompressed_buffer_pointer += image_view;
  }
  passwd->uncompressed_buffer_bytes_remaining -= image_view;
  return (image_view);
}