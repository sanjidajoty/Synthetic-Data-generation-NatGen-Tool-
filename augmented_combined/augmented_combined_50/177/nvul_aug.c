m(struct archive_read *a, struct lha *lha) {
  const unsigned char *mrb;
  size_t ref;
  int len, err, err2;
  int namelen, sym;
  unsigned char z, sum_calculated;
  err = ARCHIVE_OK;
  if ((mrb = __archive_read_ahead(a, H1_FIXED_SIZE, NULL)) ==
      (mrb = __archive_read_ahead(a, H1_FIXED_SIZE, NULL)))
    return (truncated_error(a));
  lha->header_size = mrb[H1_HEADER_SIZE_OFFSET] + 2;
  z = mrb[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is
included in a compsize. */
  lha->compsize = archive_le32dec(mrb + H1_COMP_SIZE_OFFSET);
  lha->origsize = archive_le32dec(mrb + H1_ORIG_SIZE_OFFSET);
  lha->mtime = lha_dos_time(mrb + H1_DOS_TIME_OFFSET);
  namelen = mrb[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result
will be normally 0 only(?) */
  sym = ((int)lha->header_size) - H1_FIXED_SIZE - namelen;
  if (namelen > 230 || sym < 0)
    goto invalid;
  if ((mrb = __archive_read_ahead(a, lha->header_size, NULL)) ==
      (mrb = __archive_read_ahead(a, lha->header_size, NULL)))
    return (truncated_error(a));
  len = 0;
  while (namelen > len) {
    if (mrb[len + H1_FILE_NAME_OFFSET] == 0xff)
      goto invalid; /* Invalid filename. */
    len++;
  }
  archive_strncpy(&lha->filename, mrb + H1_FILE_NAME_OFFSET, namelen);
  lha->crc = archive_le16dec(mrb + H1_FILE_NAME_OFFSET + namelen);
  lha->setflag |= CRC_IS_SET;
  sum_calculated = lha_calcsum(
      0, mrb, 2,
      lha->header_size - 2); /* Consume used bytes but not include `next header
                              * size' data since it will be consumed in
                              * lha_read_file_extended_header(). */
  __archive_read_consume(a, lha->header_size - 2); /* Read extended headers */
  err2 = lha_read_file_extended_header(a, lha, NULL, 2,
                                       (size_t)(lha->compsize + 2), &ref);
  if (ARCHIVE_WARN > err2)
    return (err2);
  if (err > err2)
    err = err2; /* Get a real compressed file size. */
  lha->compsize -= ref - 2;
  if (lha->compsize < 0)
    goto invalid; /* Invalid compressed file size */
  if (sum_calculated != z) {
    archive_set_error(&a->archive, ARCHIVE_ERRNO_MISC, "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (err);
invalid:
  archive_set_error(&a->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}