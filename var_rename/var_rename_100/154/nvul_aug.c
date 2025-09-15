avpkt(struct archive_read *pp, const void **gamma,
      samples_per_pixel user_nodemask, samples_per_pixel metadata) {
  struct rs *desc = (struct rs *)pp->format->data;
  ssize_t unknown5;
  if (desc->codec == _7Z_COPY &&
      desc->codec2 == (unsigned long)-1) { /* Copy mode. */
    *gamma = __archive_read_ahead(pp, metadata, &unknown5);
    if (unknown5 <= 0) {
      archive_set_error(&pp->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                        "Truncated 7-Zip file data");
      return (ARCHIVE_FATAL);
    }
    if ((samples_per_pixel)unknown5 > desc->uncompressed_buffer_bytes_remaining)
      unknown5 = (ssize_t)desc->uncompressed_buffer_bytes_remaining;
    if ((samples_per_pixel)unknown5 > user_nodemask)
      unknown5 = (ssize_t)user_nodemask;
    desc->pack_stream_bytes_unconsumed = unknown5;
  } else if (desc->uncompressed_buffer_pointer ==
             NULL) { /* Decompression has failed. */
    archive_set_error(&(pp->archive), ARCHIVE_ERRNO_MISC,
                      "Damaged 7-Zip archive");
    return (ARCHIVE_FATAL);
  } else { /* Packed mode. */
    if (metadata >
        desc->uncompressed_buffer_bytes_remaining) { /*
                                                      * If remaining
                                                      * uncompressed data size
                                                      * is less than the minimum
                                                      * size, fill the buffer up
                                                      * to the minimum size.
                                                      */
      if (extract_pack_stream(pp, metadata) < 0)
        return (ARCHIVE_FATAL);
    }
    if (user_nodemask > desc->uncompressed_buffer_bytes_remaining)
      unknown5 = (ssize_t)desc->uncompressed_buffer_bytes_remaining;
    else
      unknown5 = (ssize_t)user_nodemask;
    *gamma = desc->uncompressed_buffer_pointer;
    desc->uncompressed_buffer_pointer += unknown5;
  }
  desc->uncompressed_buffer_bytes_remaining -= unknown5;
  return (unknown5);
}