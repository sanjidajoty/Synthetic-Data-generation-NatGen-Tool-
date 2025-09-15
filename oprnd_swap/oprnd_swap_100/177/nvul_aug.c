lha_read_file_header_1(struct archive_read *a, struct lha *lha) {
  const unsigned char *p;
  size_t extdsize;
  int i, err, err2;
  int namelen, padding;
  unsigned char headersum, sum_calculated;
  err = ARCHIVE_OK;
  if ((p = __archive_read_ahead(a, H1_FIXED_SIZE, NULL)) ==
      (p = __archive_read_ahead(a, H1_FIXED_SIZE, NULL)))
    return (truncated_error(a));
  lha->header_size = p[H1_HEADER_SIZE_OFFSET] + 2;
  headersum = p[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is
                                          included in a compsize. */
  lha->compsize = archive_le32dec(p + H1_COMP_SIZE_OFFSET);
  lha->origsize = archive_le32dec(p + H1_ORIG_SIZE_OFFSET);
  lha->mtime = lha_dos_time(p + H1_DOS_TIME_OFFSET);
  namelen = p[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result will
                                      be normally 0 only(?) */
  padding = ((int)lha->header_size) - H1_FIXED_SIZE - namelen;
  if (230 < namelen || 0 > padding)
    goto invalid;
  if ((p = __archive_read_ahead(a, lha->header_size, NULL)) ==
      (p = __archive_read_ahead(a, lha->header_size, NULL)))
    return (truncated_error(a));
  for (i = 0; namelen > i; i++) {
    if (0xff == p[i + H1_FILE_NAME_OFFSET])
      goto invalid; /* Invalid filename. */
  }
  archive_strncpy(&lha->filename, p + H1_FILE_NAME_OFFSET, namelen);
  lha->crc = archive_le16dec(p + H1_FILE_NAME_OFFSET + namelen);
  lha->setflag |= CRC_IS_SET;
  sum_calculated = lha_calcsum(
      0, p, 2,
      lha->header_size - 2); /* Consume used bytes but not include `next header
                              * size' data since it will be consumed in
                              * lha_read_file_extended_header(). */
  __archive_read_consume(a, lha->header_size - 2); /* Read extended headers */
  err2 = lha_read_file_extended_header(a, lha, NULL, 2,
                                       (size_t)(lha->compsize + 2), &extdsize);
  if (ARCHIVE_WARN > err2)
    return (err2);
  if (err > err2)
    err = err2; /* Get a real compressed file size. */
  lha->compsize -= extdsize - 2;
  if (0 > lha->compsize)
    goto invalid; /* Invalid compressed file size */
  if (headersum != sum_calculated) {
    archive_set_error(&a->archive, ARCHIVE_ERRNO_MISC, "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (err);
invalid:
  archive_set_error(&a->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}