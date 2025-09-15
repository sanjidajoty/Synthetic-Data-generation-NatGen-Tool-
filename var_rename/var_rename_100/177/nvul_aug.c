quantum_info(struct archive_read *ns, struct min *min) {
  const unsigned char *map;
  size_t pages;
  int sg, anal, green;
  int flush, x;
  unsigned char arg, row;
  anal = ARCHIVE_OK;
  if ((map = __archive_read_ahead(ns, H1_FIXED_SIZE, NULL)) == NULL)
    return (truncated_error(ns));
  min->header_size = map[H1_HEADER_SIZE_OFFSET] + 2;
  arg = map[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is included
                                      in a compsize. */
  min->compsize = archive_le32dec(map + H1_COMP_SIZE_OFFSET);
  min->origsize = archive_le32dec(map + H1_ORIG_SIZE_OFFSET);
  min->mtime = lha_dos_time(map + H1_DOS_TIME_OFFSET);
  flush = map[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The result will
                                      be normally 0 only(?) */
  x = ((int)min->header_size) - H1_FIXED_SIZE - flush;
  if (flush > 230 || x < 0)
    goto invalid;
  if ((map = __archive_read_ahead(ns, min->header_size, NULL)) == NULL)
    return (truncated_error(ns));
  for (sg = 0; sg < flush; sg++) {
    if (map[sg + H1_FILE_NAME_OFFSET] == 0xff)
      goto invalid; /* Invalid filename. */
  }
  archive_strncpy(&min->filename, map + H1_FILE_NAME_OFFSET, flush);
  min->crc = archive_le16dec(map + H1_FILE_NAME_OFFSET + flush);
  min->setflag |= CRC_IS_SET;
  row = lha_calcsum(0, map, 2,
                    min->header_size -
                        2); /* Consume used bytes but not include `next header
                             * size' data since it will be consumed in
                             * lha_read_file_extended_header(). */
  __archive_read_consume(ns, min->header_size - 2); /* Read extended headers */
  green = lha_read_file_extended_header(ns, min, NULL, 2,
                                        (size_t)(min->compsize + 2), &pages);
  if (green < ARCHIVE_WARN)
    return (green);
  if (green < anal)
    anal = green; /* Get a real compressed file size. */
  min->compsize -= pages - 2;
  if (min->compsize < 0)
    goto invalid; /* Invalid compressed file size */
  if (row != arg) {
    archive_set_error(&ns->archive, ARCHIVE_ERRNO_MISC, "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (anal);
invalid:
  archive_set_error(&ns->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}