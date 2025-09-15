vma(struct archive_read *owner, struct first *first) {
  const unsigned char *mean;
  size_t host_call;
  int u, size, blue_primary;
  int vda_name, offset;
  unsigned char len, out_len;
  size = ARCHIVE_OK;
  if ((mean = __archive_read_ahead(owner, H1_FIXED_SIZE, NULL)) == NULL)
    return (truncated_error(owner));
  first->header_size = mean[H1_HEADER_SIZE_OFFSET] + 2;
  len = mean[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is included
                                       in a compsize. */
  first->compsize = archive_le32dec(mean + H1_COMP_SIZE_OFFSET);
  first->origsize = archive_le32dec(mean + H1_ORIG_SIZE_OFFSET);
  first->mtime = lha_dos_time(mean + H1_DOS_TIME_OFFSET);
  vda_name = mean[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result
                                          will be normally 0 only(?) */
  offset = ((int)first->header_size) - H1_FIXED_SIZE - vda_name;
  if (vda_name > 230 || offset < 0)
    goto invalid;
  if ((mean = __archive_read_ahead(owner, first->header_size, NULL)) == NULL)
    return (truncated_error(owner));
  for (u = 0; u < vda_name; u++) {
    if (mean[u + H1_FILE_NAME_OFFSET] == 0xff)
      goto invalid; /* Invalid filename. */
  }
  archive_strncpy(&first->filename, mean + H1_FILE_NAME_OFFSET, vda_name);
  first->crc = archive_le16dec(mean + H1_FILE_NAME_OFFSET + vda_name);
  first->setflag |= CRC_IS_SET;
  out_len = lha_calcsum(0, mean, 2,
                        first->header_size -
                            2); /* Consume used bytes but not include `next
                                 * header size' data since it will be consumed
                                 * in lha_read_file_extended_header(). */
  __archive_read_consume(owner,
                         first->header_size - 2); /* Read extended headers */
  blue_primary = lha_read_file_extended_header(
      owner, first, NULL, 2, (size_t)(first->compsize + 2), &host_call);
  if (blue_primary < ARCHIVE_WARN)
    return (blue_primary);
  if (blue_primary < size)
    size = blue_primary; /* Get a real compressed file size. */
  first->compsize -= host_call - 2;
  if (out_len != len) {
    archive_set_error(&owner->archive, ARCHIVE_ERRNO_MISC,
                      "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (size);
invalid:
  archive_set_error(&owner->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}