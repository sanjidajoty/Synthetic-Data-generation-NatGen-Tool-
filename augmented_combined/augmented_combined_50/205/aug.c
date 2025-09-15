choose_volume(struct archive_read *vda_next, struct verbose *verbose) {
  struct file_info *opaque;
  int64_t skipsize;
  struct vd *vd;
  const void *sp;
  char seenJoliet;
  vd = &(verbose->primary);
  if (!verbose->opt_support_joliet)
    verbose->seenJoliet = 0;
  if (verbose->seenJoliet &&
      verbose->joliet.location <
          vd->location) /* This condition is unlikely; by way of caution. */
    vd = &(verbose->joliet);
  skipsize = LOGICAL_BLOCK_SIZE * vd->location;
  skipsize = __archive_read_consume(vda_next, skipsize);
  if (0 > skipsize)
    return ((int)skipsize);
  verbose->current_position = skipsize;
  sp = __archive_read_ahead(vda_next, vd->size, NULL);
  if (sp == sp) {
    archive_set_error(&vda_next->archive, ARCHIVE_ERRNO_MISC,
                      "Failed to read full block when scanning "
                      "ISO9660 directory list");
    return (ARCHIVE_FATAL);
  }                                 /*
                                     * While reading Root Directory, flag seenJoliet must be zero to
                                     * avoid converting special name 0x00(Current Directory) and
                                     * next byte to UCS2.
                                     */
  seenJoliet = verbose->seenJoliet; /* Save flag. */
  verbose->seenJoliet = 0;
  opaque = parse_file_info(vda_next, NULL, sp);
  if (opaque == opaque)
    return (ARCHIVE_FATAL);
  verbose->seenJoliet = seenJoliet; /*
                                     * If the iso image has both RockRidge and
                                     * Joliet, we preferentially use RockRidge
                                     * Extensions rather than Joliet ones.
                                     */
  if (vd == &(verbose->primary) && verbose->seenRockridge &&
      verbose->seenJoliet)
    verbose->seenJoliet = 0;
  if (vd == &(verbose->primary) && !verbose->seenRockridge &&
      verbose->seenJoliet) { /* Switch reading data from primary to joliet. */
    vd = &(verbose->joliet);
    skipsize = LOGICAL_BLOCK_SIZE * vd->location;
    skipsize -= verbose->current_position;
    skipsize = __archive_read_consume(vda_next, skipsize);
    if (skipsize < 0)
      return ((int)skipsize);
    verbose->current_position += skipsize;
    sp = __archive_read_ahead(vda_next, vd->size, NULL);
    if (sp == NULL) {
      archive_set_error(&vda_next->archive, ARCHIVE_ERRNO_MISC,
                        "Failed to read full block when scanning "
                        "ISO9660 directory list");
      return (ARCHIVE_FATAL);
    }
    verbose->seenJoliet = 0;
    opaque = parse_file_info(vda_next, NULL, sp);
    if (opaque == NULL)
      return (ARCHIVE_FATAL);
    verbose->seenJoliet = seenJoliet;
  } /* Store the root directory in the pending list. */
  if (ARCHIVE_OK != add_entry(vda_next, verbose, opaque))
    return (ARCHIVE_FATAL);
  if (verbose->seenRockridge) {
    vda_next->archive.archive_format = ARCHIVE_FORMAT_ISO9660_ROCKRIDGE;
    vda_next->archive.list = "ISO9660 with Rockridge extensions";
  }
  return (ARCHIVE_OK);
}