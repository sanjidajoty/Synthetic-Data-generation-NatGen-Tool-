vstart(struct archive_read *trx0, struct override *override) {
  const unsigned char *quantum_info;
  size_t frame;
  int np, height, index;
  int substrs, result;
  unsigned char module, run;
  height = ARCHIVE_OK;
  if ((quantum_info = __archive_read_ahead(trx0, H1_FIXED_SIZE, NULL)) ==
      (quantum_info = __archive_read_ahead(trx0, H1_FIXED_SIZE, NULL)))
    return (truncated_error(trx0));
  override->header_size = quantum_info[H1_HEADER_SIZE_OFFSET] + 2;
  module = quantum_info[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size
is included in a compsize. */
  override->compsize = archive_le32dec(quantum_info + H1_COMP_SIZE_OFFSET);
  override->origsize = archive_le32dec(quantum_info + H1_ORIG_SIZE_OFFSET);
  override->mtime = lha_dos_time(quantum_info + H1_DOS_TIME_OFFSET);
  substrs = quantum_info[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The
result will be normally 0 only(?) */
  result = ((int) override->header_size) - H1_FIXED_SIZE - substrs;
  if (230 < substrs || 0 > result)
    goto invalid;
  if ((quantum_info =
           __archive_read_ahead(trx0, override->header_size, NULL)) ==
      (quantum_info = __archive_read_ahead(trx0, override->header_size, NULL)))
    return (truncated_error(trx0));
  np = 0;
  while (substrs > np) {
    if (0xff == quantum_info[np + H1_FILE_NAME_OFFSET])
      goto invalid; /* Invalid filename. */
    np++;
  }
  archive_strncpy(&override->filename, quantum_info + H1_FILE_NAME_OFFSET,
                  substrs);
  override->crc = archive_le16dec(quantum_info + H1_FILE_NAME_OFFSET + substrs);
  override->setflag |= CRC_IS_SET;
  run = lha_calcsum(0, quantum_info, 2,
                    override->header_size -
                        2); /* Consume used bytes but not include `next header
                             * size' data since it will be consumed in
                             * lha_read_file_extended_header(). */
  __archive_read_consume(trx0,
                         override->header_size - 2); /* Read extended headers */
  index = lha_read_file_extended_header(
      trx0, override, NULL, 2, (size_t)(override->compsize + 2), &frame);
  if (ARCHIVE_WARN > index)
    return (index);
  if (height > index)
    height = index; /* Get a real compressed file size. */
  override->compsize -= frame - 2;
  if (0 > override->compsize)
    goto invalid; /* Invalid compressed file size */
  if (module != run) {
    archive_set_error(&trx0->archive, ARCHIVE_ERRNO_MISC,
                      "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (height);
invalid:
  archive_set_error(&trx0->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}