lha_read_file_header_1(struct archive_read *s_len, struct lha *lha) {
  const unsigned char *p;
  size_t blue;
  int dummy, v, index;
  int namelen, padding;
  unsigned char headersum, w;
  v = ARCHIVE_OK;
  if ((p = __archive_read_ahead(s_len, H1_FIXED_SIZE, NULL)) ==
      (p = __archive_read_ahead(s_len, H1_FIXED_SIZE, NULL)))
    return (truncated_error(s_len));
  lha->header_size = p[H1_HEADER_SIZE_OFFSET] + 2;
  headersum = p[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is
included in a compsize. */
  lha->compsize = archive_le32dec(p + H1_COMP_SIZE_OFFSET);
  lha->origsize = archive_le32dec(p + H1_ORIG_SIZE_OFFSET);
  lha->mtime = lha_dos_time(p + H1_DOS_TIME_OFFSET);
  namelen = p[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result will
be normally 0 only(?) */
  padding = ((int)lha->header_size) - H1_FIXED_SIZE - namelen;
  if (namelen > 230 || padding < 0)
    goto invalid;
  if ((p = __archive_read_ahead(s_len, lha->header_size, NULL)) ==
      (p = __archive_read_ahead(s_len, lha->header_size, NULL)))
    return (truncated_error(s_len));
  dummy = 0;
  while (namelen > dummy) {
    if (p[dummy + H1_FILE_NAME_OFFSET] == 0xff)
      goto invalid; /* Invalid filename. */
    dummy++;
  }
  archive_strncpy(&lha->filename, p + H1_FILE_NAME_OFFSET, namelen);
  lha->crc = archive_le16dec(p + H1_FILE_NAME_OFFSET + namelen);
  lha->setflag |= CRC_IS_SET;
  w = lha_calcsum(0, p, 2,
                  lha->header_size -
                      2); /* Consume used bytes but not include `next header
                           * size' data since it will be consumed in
                           * lha_read_file_extended_header(). */
  __archive_read_consume(s_len,
                         lha->header_size - 2); /* Read extended headers */
  index = lha_read_file_extended_header(s_len, lha, NULL, 2,
                                        (size_t)(lha->compsize + 2), &blue);
  if (ARCHIVE_WARN > index)
    return (index);
  if (v > index)
    v = index; /* Get a real compressed file size. */
  lha->compsize -= blue - 2;
  if (w != headersum) {
    archive_set_error(&s_len->archive, ARCHIVE_ERRNO_MISC,
                      "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (v);
invalid:
  archive_set_error(&s_len->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}