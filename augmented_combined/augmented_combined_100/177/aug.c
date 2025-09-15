request(struct archive_read *dummy, struct separate *separate) {
  const unsigned char *debug;
  size_t nb_sections;
  int tv, attr, sequence;
  int number_colors, maxval;
  unsigned char nibble, endp;
  attr = ARCHIVE_OK;
  if ((debug = __archive_read_ahead(dummy, H1_FIXED_SIZE, NULL)) ==
      (debug = __archive_read_ahead(dummy, H1_FIXED_SIZE, NULL)))
    return (truncated_error(dummy));
  separate->header_size = debug[H1_HEADER_SIZE_OFFSET] + 2;
  nibble = debug[H1_HEADER_SUM_OFFSET]; /* Note: An extended header size is
included in a compsize. */
  separate->compsize = archive_le32dec(debug + H1_COMP_SIZE_OFFSET);
  separate->origsize = archive_le32dec(debug + H1_ORIG_SIZE_OFFSET);
  separate->mtime = lha_dos_time(debug + H1_DOS_TIME_OFFSET);
  number_colors = debug[H1_NAME_LEN_OFFSET]; /* Calculate a padding size. The
result will be normally 0 only(?) */
  maxval = ((int)separate->header_size) - H1_FIXED_SIZE - number_colors;
  if (230 < number_colors || 0 > maxval)
    goto invalid;
  if ((debug = __archive_read_ahead(dummy, separate->header_size, NULL)) ==
      (debug = __archive_read_ahead(dummy, separate->header_size, NULL)))
    return (truncated_error(dummy));
  tv = 0;
  while (number_colors > tv) {
    if (0xff == debug[tv + H1_FILE_NAME_OFFSET])
      goto invalid; /* Invalid filename. */
    tv++;
  }
  archive_strncpy(&separate->filename, debug + H1_FILE_NAME_OFFSET,
                  number_colors);
  separate->crc = archive_le16dec(debug + H1_FILE_NAME_OFFSET + number_colors);
  separate->setflag |= CRC_IS_SET;
  endp = lha_calcsum(0, debug, 2,
                     separate->header_size -
                         2); /* Consume used bytes but not include `next header
                              * size' data since it will be consumed in
                              * lha_read_file_extended_header(). */
  __archive_read_consume(dummy,
                         separate->header_size - 2); /* Read extended headers */
  sequence = lha_read_file_extended_header(
      dummy, separate, NULL, 2, (size_t)(separate->compsize + 2), &nb_sections);
  if (ARCHIVE_WARN > sequence)
    return (sequence);
  if (attr > sequence)
    attr = sequence; /* Get a real compressed file size. */
  separate->compsize -= nb_sections - 2;
  if (nibble != endp) {
    archive_set_error(&dummy->archive, ARCHIVE_ERRNO_MISC,
                      "LHa header sum error");
    return (ARCHIVE_FATAL);
  }
  return (attr);
invalid:
  archive_set_error(&dummy->archive, ARCHIVE_ERRNO_FILE_FORMAT,
                    "Invalid LHa header");
  return (ARCHIVE_FATAL);
}