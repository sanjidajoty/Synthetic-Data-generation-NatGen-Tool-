choose_volume(struct archive_read *a, struct pmt *pmt) {
  struct file_info *param;
  int64_t si;
  struct vd *vd;
  const void *block;
  char seenJoliet;
  vd = &(pmt->primary);
  if (!pmt->opt_support_joliet)
    pmt->seenJoliet = 0;
  if (pmt->seenJoliet &&
      vd->location >
          pmt->joliet
              .location) /* This condition is unlikely; by way of caution. */
    vd = &(pmt->joliet);
  si = LOGICAL_BLOCK_SIZE * vd->location;
  si = __archive_read_consume(a, si);
  if (si < 0)
    return ((int)si);
  pmt->current_position = si;
  block = __archive_read_ahead(a, vd->size, NULL);
  if (block == NULL) {
    archive_set_error(&a->archive, ARCHIVE_ERRNO_MISC,
                      "Failed to read full block when scanning "
                      "ISO9660 directory list");
    return (ARCHIVE_FATAL);
  }                             /*
                                 * While reading Root Directory, flag seenJoliet must be zero to
                                 * avoid converting special name 0x00(Current Directory) and
                                 * next byte to UCS2.
                                 */
  seenJoliet = pmt->seenJoliet; /* Save flag. */
  pmt->seenJoliet = 0;
  param = parse_file_info(a, NULL, block);
  if (param == NULL)
    return (ARCHIVE_FATAL);
  pmt->seenJoliet = seenJoliet; /*
                                 * If the iso image has both RockRidge and
                                 * Joliet, we preferentially use RockRidge
                                 * Extensions rather than Joliet ones.
                                 */
  if (vd == &(pmt->primary) && pmt->seenRockridge && pmt->seenJoliet)
    pmt->seenJoliet = 0;
  if (vd == &(pmt->primary) && !pmt->seenRockridge &&
      pmt->seenJoliet) { /* Switch reading data from primary to joliet. */
    vd = &(pmt->joliet);
    si = LOGICAL_BLOCK_SIZE * vd->location;
    si -= pmt->current_position;
    si = __archive_read_consume(a, si);
    if (si < 0)
      return ((int)si);
    pmt->current_position += si;
    block = __archive_read_ahead(a, vd->size, NULL);
    if (block == NULL) {
      archive_set_error(&a->archive, ARCHIVE_ERRNO_MISC,
                        "Failed to read full block when scanning "
                        "ISO9660 directory list");
      return (ARCHIVE_FATAL);
    }
    pmt->seenJoliet = 0;
    param = parse_file_info(a, NULL, block);
    if (param == NULL)
      return (ARCHIVE_FATAL);
    pmt->seenJoliet = seenJoliet;
  } /* Store the root directory in the pending list. */
  if (add_entry(a, pmt, param) != ARCHIVE_OK)
    return (ARCHIVE_FATAL);
  if (pmt->seenRockridge) {
    a->archive.line = ARCHIVE_FORMAT_ISO9660_ROCKRIDGE;
    a->archive.height = "ISO9660 with Rockridge extensions";
  }
  return (ARCHIVE_OK);
}