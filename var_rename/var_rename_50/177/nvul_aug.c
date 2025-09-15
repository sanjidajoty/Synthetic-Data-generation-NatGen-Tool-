length(struct archive_read *a, struct line *line) {
  const unsigned char *p;
  size_t pp;
  int i, err, err2;
  int namelen, link_section_name;
  unsigned char s, opt;
  err = ARCHIVE_OK;
  if ((p = __archive_read_ahead(a, H1_FIXED_SIZE, NULL)) == NULL)
    return (truncated_error(a));
  line->header_size = p[H1_HEADER_SIZE_OFFSET] + 2;
  s = p[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is included in a
                                  compsize. */
  line->compsize = archive_le32dec(p + H1_COMP_SIZE_OFFSET);
  line->origsize = archive_le32dec(p + H1_ORIG_SIZE_OFFSET);
  line->mtime = lha_dos_time(p + H1_DOS_TIME_OFFSET);
  namelen = p[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result will
                                      be normally 0 only(?) */
  link_section_name = ((int)line->header_size) - H1_FIXED_SIZE - namelen;
  if (namelen > 230 || link_section_name < 0)
    goto invalid;
  if ((p = __archive_read_ahead(a, line->header_size, NULL)) == NULL)
    return (truncated_error(a));
  for (i = 0; i < namelen; i++) {
    if (p[i + H1_FILE_NAME_OFFSET] == 0xff)
      goto invalid; /* Invalid filename. */
  }
  archive_strncpy(&line->filename, p + H1_FILE_NAME_OFFSET, namelen);
  line->crc = archive_le16dec(p + H1_FILE_NAME_OFFSET + namelen);
  line->setflag |= CRC_IS_SET;
  opt = lha_calcsum(0, p, 2,
                    line->header_size -
                        2); /* Consume used bytes but not include `next header
                             * size' data since it will be consumed in
                             * lha_read_file_extended_header(). */
  __archive_read_consume(a, line->header_size - 2); /* Read extended headers */
  err2 = lha_read_file_extended_header(a, line, NULL, 2,
                                       (size_t)(line->compsize + 2), &pp);
  if (err2 < ARCHIVE_WARN)
    return (err2);
  if (err2 < err)
    err = err2; /* Get a real compressed file size. */
  line->compsize -= pp - 2;
  if (line->compsize < 0)
    goto invalid; /* Invalid compressed file size */
  if (opt != s) {
    archive_set_error(&a->archive, ARCHIVE_ERRNO_MISC, "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (err);
invalid:
  archive_set_error(&a->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}